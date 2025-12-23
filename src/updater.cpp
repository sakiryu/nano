#include "updater.h"
#include "logger.h"

#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkRequest>
#include <QtNetwork/QNetworkReply>
#include <QFile>
#include <QCryptographicHash>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <atomic>
#include <algorithm>
#include <chrono>
#include <unordered_map>
#include <mutex>

using nano::ServerPatchList;

using NetResult = std::expected<std::pair<std::string, std::string>, std::string>;
using OnNetProgress = std::function<void(std::string_view url, std::int64_t received, std::int64_t total)>;

namespace
{
	struct DownloadState
	{
		std::chrono::steady_clock::time_point start_time;
		std::int64_t last_received = 0;
		std::chrono::steady_clock::time_point last_time;
	};

	struct DownloadContext
	{
		std::vector<std::string> update_queue;
		std::vector<std::string> urls;
		std::shared_ptr<std::atomic<size_t>> files_remaining;
		std::shared_ptr<std::string> first_error;
		std::shared_ptr<std::mutex> error_mutex;
		std::shared_ptr<std::unordered_map<std::string, DownloadState>> download_states;
		std::shared_ptr<std::mutex> states_mutex;
		OnUpdateProgress on_progress;
		std::function<void(UpdateResult)> on_done;

		std::string find_file_name(std::string_view url) const
		{
			for (size_t i = 0; i < urls.size(); ++i)
			{
				if (urls[i] == url)
				{
					return update_queue[i];
				}
			}
			return "";
		}

		void set_error(std::string const& error)
		{
			std::lock_guard lock(*error_mutex);
			if (!first_error->empty())
			{
				return;
			}
			
			*first_error = error;
		}

		void handle_completion(NetResult result)
		{
			if (!result)
			{
				set_error(result.error());
				check_all_done();
				return;
			}

			auto const& [url, data] = *result;
			auto file_name = find_file_name(url);

			if (file_name.empty())
			{
				set_error("Unknown file: " + url);
				check_all_done();
				return;
			}

			save_file(file_name, data);
			check_all_done();
		}

		void save_file(std::string const& file_name, std::string const& data)
		{
			auto file_path = std::filesystem::path(file_name);
			if (file_path.has_parent_path())
			{
				std::filesystem::create_directories(file_path.parent_path());
			}

			std::ofstream out(file_name, std::ios::binary);
			if (!out)
			{
				set_error("Could not open: " + file_name);
				return;
			}

			out << data;
			if (out.fail())
			{
				set_error("Write failed: " + file_name);
				return;
			}

			if (on_progress)
			{
				on_progress(file_name, 100, 0.0);
			}
		}

		void check_all_done()
		{
			if (--(*files_remaining) != 0 || !on_done)
			{
				return;
			}

			if (!first_error->empty())
			{
				on_done(std::unexpected(*first_error));
				return;
			}
			on_done({});
		}

		void handle_progress(std::string_view url, std::int64_t received, std::int64_t total)
		{
			if (!on_progress)
			{
				return;
			}

			auto now = std::chrono::steady_clock::now();
			double speed = 0.0;
			int percent = (total > 0) ? static_cast<int>((received * 100) / total) : 0;

			{
				std::lock_guard<std::mutex> lock(*states_mutex);
				auto& state = (*download_states)[std::string(url)];

				if (state.last_received == 0)
				{
					state.start_time = now;
					state.last_time = now;
				}

				auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - state.last_time).count();
				if (elapsed > 100)
				{
					speed = (received - state.last_received) * 1000.0 / elapsed;
					state.last_received = received;
					state.last_time = now;
				}
			}

			if (speed <= 0)
			{
				return;
			}

			auto file_name = find_file_name(url);
			if (file_name.empty())
			{
				return;
			}

			on_progress(file_name, percent, speed);
		}
	};
}

class Updater::NetImpl : public QObject
{
	QNetworkAccessManager m_network;

	void on_finished(QNetworkReply* response, std::function<void(NetResult)> const& on_done)
	{
		if (response->error() != QNetworkReply::NoError)
		{
			auto error_msg = response->errorString().toStdString();
			log().error("Network error: {}", error_msg);
			log().error("URL: {}", response->url().toString().toStdString());

			if (on_done)
				on_done(std::unexpected(error_msg));

			response->deleteLater();
			return;
		}

		if (on_done)
		{
			auto full_url = response->url().toString().toStdString();
			auto data = response->readAll().toStdString();
			on_done(std::pair{ full_url, data });
		}

		response->deleteLater();
	}

	static void on_ssl_errors(QList<QSslError> const& errors)
	{
		for (auto const& e : errors)
		{
			log().warn("SSL error: {}", e.errorString().toStdString());
		}
	}

	static void on_error(QNetworkReply::NetworkError code)
	{
		log().error("Network error code: {}", static_cast<int>(code));
	}

public:
	void get(std::string_view url, std::function<void(NetResult)> on_done, OnNetProgress on_progress = {})
	{
		auto request = QNetworkRequest{ QString::fromUtf8(url.data(), url.size()) };
		request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);

		auto reply = m_network.get(request);
		if (!reply)
		{
			return;
		}

		connect(reply, &QNetworkReply::finished, this, [this, reply, on_done]() {
			on_finished(reply, on_done);
		});

		connect(reply, &QNetworkReply::sslErrors, this, &NetImpl::on_ssl_errors);
		connect(reply, &QNetworkReply::errorOccurred, this, &NetImpl::on_error);

		if (!on_progress)
		{
			return;
		}

		auto url_copy = std::string(url);
		connect(reply, &QNetworkReply::downloadProgress, this,
			[on_progress, url_copy](std::int64_t received, std::int64_t total) {
				on_progress(url_copy, received, total);
			});
	}

	void get_all(std::vector<std::string> const& urls,
		std::function<void(NetResult)> on_done,
		OnNetProgress on_progress = {})
	{
		for (auto const& url : urls)
		{
			get(url, on_done, on_progress);
		}
	}
};

Updater::Updater(SettingsPtr settings) :
	m_net{ std::make_unique<NetImpl>() },
	m_settings{ std::move(settings) },
	m_patch_list{},
	m_update_queue{}
{
}

Updater::~Updater() = default;

void Updater::check_for_updates(std::function<void(CheckResult)> on_done)
{
	auto const& server_url = m_settings->patch_url;

	m_patch_list.clear();
	m_update_queue.clear();

	m_net->get(server_url, [this, on_done](NetResult result) {
		if (!result)
		{
			if (on_done)
			{
				on_done(std::unexpected(result.error()));
			}
			return;
		}

		try
		{
			auto stream = std::istringstream{ result->second, std::ios::binary };
			auto patches = JsonSerializer::deserialize<ServerPatchList>(std::move(stream));
			m_patch_list.swap(patches.patch_list);
			compare_files_hash();

			if (on_done)
			{
				on_done(!m_update_queue.empty());
			}
		}
		catch (std::exception const& e)
		{
			log().error("Failed to parse patch list: {}", e.what());
			if (on_done)
			{
				on_done(std::unexpected(std::string(e.what())));
			}
		}
	});
}

void Updater::begin_update(OnUpdateProgress on_progress, std::function<void(UpdateResult)> on_done)
{
	if (m_update_queue.empty() && !m_patch_list.empty())
	{
		compare_files_hash();
	}

	if (m_update_queue.empty())
	{
		if (on_done)
		{
			on_done({});
		}
		return;
	}

	backup_directory(m_update_queue);

	auto patch_url = m_settings->patch_url;
	auto last_slash = patch_url.rfind('/');
	auto base_url = (last_slash != std::string::npos)
		? patch_url.substr(0, last_slash + 1)
		: patch_url + "/";

	std::vector<std::string> urls;
	for (auto const& file : m_update_queue)
	{
		auto url_path = file;
		std::replace(url_path.begin(), url_path.end(), '\\', '/');
		urls.push_back(base_url + url_path);
	}

	auto ctx = std::make_shared<DownloadContext>(DownloadContext{
		.update_queue = m_update_queue,
		.urls = urls,
		.files_remaining = std::make_shared<std::atomic<size_t>>(urls.size()),
		.first_error = std::make_shared<std::string>(),
		.error_mutex = std::make_shared<std::mutex>(),
		.download_states = std::make_shared<std::unordered_map<std::string, DownloadState>>(),
		.states_mutex = std::make_shared<std::mutex>(),
		.on_progress = on_progress,
		.on_done = on_done
	});

	m_net->get_all(urls,
		[ctx](NetResult result) { ctx->handle_completion(std::move(result)); },
		[ctx](std::string_view url, std::int64_t received, std::int64_t total) {
			ctx->handle_progress(url, received, total);
		}
	);
}

void Updater::compare_files_hash()
{
	for (auto const& [file_name, file_hash] : m_patch_list)
	{
		auto file = QFile{ QString::fromStdString(file_name) };

		if (!file.exists())
		{
			m_update_queue.push_back(file_name);
			continue;
		}

		if (!file.open(QFile::ReadOnly))
		{
			continue;
		}

		auto hash = QCryptographicHash{ QCryptographicHash::Sha256 };
		if (!hash.addData(&file))
		{
			log().warn("Failed to hash: {}", file_name);
			continue;
		}

		auto local_hash = hash.result().toHex().toStdString();
		if (local_hash == file_hash)
		{
			continue;
		}

		log().info("Hash mismatch: {} (local: {}, remote: {})", file_name, local_hash, file_hash);
		m_update_queue.push_back(file_name);
	}
}

void Updater::backup_directory(std::vector<std::string> const& files)
{
	namespace fs = std::filesystem;
	constexpr auto patch_path = "patch/.backup";

	if (!fs::exists(patch_path) && !fs::create_directories(patch_path))
	{
		throw std::runtime_error("Couldn't create backup folder.");
	}

	for (auto const& file : files)
	{
		if (!fs::exists(file))
		{
			continue;
		}
		fs::rename(file, fs::path(patch_path) / fs::path(file).filename());
	}
}
