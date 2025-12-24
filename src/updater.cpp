#include "updater.h"
#include "json_serializer.h"
#include "logger.h"

#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkRequest>
#include <QtNetwork/QNetworkReply>
#include <QFile>
#include <QCryptographicHash>
#include <QTimer>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <atomic>
#include <algorithm>
#include <ranges>
#include <chrono>
#include <unordered_map>
#include <mutex>

using nano::ServerPatchList;

using NetResult = std::expected<std::pair<std::string, std::string>, std::string>;
using OnNetDone = std::function<void(NetResult)>;
using OnNetProgress = std::function<void(std::string_view url, std::int64_t received, std::int64_t total)>;

namespace
{
	constexpr auto BackupPath = "patch/.backup";
	constexpr int MaxRetries = 3;
	constexpr int RequestTimeoutMs = 30000;
	constexpr std::int64_t MaxDownloadSize = 500 * 1024 * 1024;

	static bool is_https(std::string_view url)
	{
		return url.starts_with("https://") || url.starts_with("HTTPS://");
	}

	static std::uintmax_t get_available_disk_space()
	{
		std::error_code ec;
		auto info = std::filesystem::space(std::filesystem::current_path(), ec);
		return ec ? 0 : info.available;
	}

	static std::string get_base_url(std::string_view url)
	{
		if (auto pos = url.rfind('/'); pos != std::string_view::npos)
		{
			return std::string{url.substr(0, pos + 1)};
		}
		return "/";
	}

	static std::vector<std::string> build_download_urls(std::string_view base_url, std::vector<std::string> const& files)
	{
		const auto to_url = [&](std::string file) {
			std::ranges::replace(file, '\\', '/');
			return std::string(base_url) + file;
		};
		return files 
			| std::views::transform(to_url)
			| std::ranges::to<std::vector>();
	}

	static bool is_safe_path(std::string_view path)
	{
		namespace fs = std::filesystem;
		auto normalized = fs::weakly_canonical(fs::current_path() / path);
		auto base = fs::weakly_canonical(fs::current_path());

		auto [base_end, norm_it] = std::mismatch(base.begin(), base.end(), normalized.begin());
		return base_end == base.end();
	}

	static std::string compute_sha256(std::string_view data)
	{
		QCryptographicHash hash{ QCryptographicHash::Sha256 };
		hash.addData(QByteArray::fromRawData(data.data(), static_cast<int>(data.size())));
		return hash.result().toHex().toStdString();
	}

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
		nano::PatchList expected_hashes;
		std::atomic<size_t> files_remaining;
		std::string first_error;
		std::mutex error_mutex;
		std::unordered_map<std::string, DownloadState> download_states;
		std::mutex states_mutex;
		OnUpdateProgress on_progress;
		OnUpdateDone on_done;

		DownloadContext(
			std::vector<std::string> queue,
			std::vector<std::string> url_list,
			nano::PatchList hashes,
			OnUpdateProgress progress,
			OnUpdateDone done
		) : update_queue(std::move(queue)),
			urls(std::move(url_list)),
			expected_hashes(std::move(hashes)),
			files_remaining(urls.size()),
			on_progress(std::move(progress)),
			on_done(std::move(done))
		{}

		std::string find_file_name(std::string_view url) const
		{
			auto it = std::ranges::find(urls, url);
			return it != urls.end() ? update_queue[it - urls.begin()] : std::string{};
		}

		void set_error(std::string const& error)
		{
			std::lock_guard lock(error_mutex);
			if (first_error.empty())
			{
				first_error = error;
			}
		}

		bool has_error() const
		{
			std::lock_guard lock(const_cast<std::mutex&>(error_mutex));
			return !first_error.empty();
		}

		void handle_completion(NetResult result)
		{
			if (!result)
			{
				set_error(result.error());
			}
			else if (auto file = find_file_name(result->first); file.empty())
			{
				set_error("Unknown file: " + result->first);
			}
			else
			{
				save_file(file, result->second);
			}
			check_all_done();
		}

		void save_file(std::string_view file_name, std::string_view data)
		{
			namespace fs = std::filesystem;

			auto it = expected_hashes.find(std::string(file_name));
			if (it != expected_hashes.end())
			{
				auto actual_hash = compute_sha256(data);
				if (actual_hash != it->second)
				{
					log().error("Hash mismatch for {}: expected {}, got {}",
						file_name, it->second, actual_hash);
					return set_error("Hash verification failed: " + std::string(file_name));
				}
			}

			auto path = fs::path(file_name);
			if (path.has_parent_path())
			{
				fs::create_directories(path.parent_path());
			}

			std::ofstream out(path, std::ios::binary);
			if (!out)
			{
				return set_error("Could not open: " + std::string(file_name));
			}

			out.write(data.data(), static_cast<std::streamsize>(data.size()));
			if (out.fail())
			{
				return set_error("Write failed: " + std::string(file_name));
			}

			if (on_progress)
			{
				on_progress(file_name, 100, 0.0);
			}
		}

		void check_all_done()
		{
			if (--files_remaining != 0 || !on_done)
			{
				return;
			}

			if (has_error())
			{
				rollback();
				on_done(std::unexpected(first_error));
			}
			else
			{
				cleanup_backup();
				on_done({});
			}
		}

		void rollback()
		{
			namespace fs = std::filesystem;
			log().info("Rolling back update due to error...");

			for (auto const& file : update_queue)
			{
				auto backup = fs::path(BackupPath) / file;
				if (fs::exists(backup))
				{
					std::error_code ec;
					fs::rename(backup, file, ec);
					if (ec)
					{
						log().warn("Failed to restore {}: {}", file, ec.message());
					}
				}
			}
		}

		void cleanup_backup()
		{
			namespace fs = std::filesystem;
			std::error_code ec;
			fs::remove_all(BackupPath, ec);
		}

		void handle_progress(std::string_view url, std::int64_t received, std::int64_t total)
		{
			if (!on_progress)
			{
				return;
			}
			
			auto now = std::chrono::steady_clock::now();
			double speed = 0.0;
			int percent = total > 0 ? static_cast<int>((received * 100) / total) : 0;

			{
				std::lock_guard lock(states_mutex);
				auto& state = download_states[std::string(url)];

				if (state.last_received == 0)
				{
					state.start_time = state.last_time = now;
				}

				const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
					now - state.last_time
				).count();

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

			if (auto file_name = find_file_name(url); !file_name.empty())
			{
				on_progress(file_name, percent, speed);
			}
		}
	};
}

class Updater::NetImpl : public QObject
{
	QNetworkAccessManager m_network;
	std::unordered_map<std::string, int> m_retry_counts;
	std::mutex m_retry_mutex;

	void on_finished(QNetworkReply* response, std::string url, OnNetDone on_done, OnNetProgress on_progress)
	{
		const auto cleanup = [response] { response->deleteLater(); };

		if (response->error() != QNetworkReply::NoError)
		{
			const auto error_msg = response->errorString().toStdString();

			{
				std::lock_guard lock(m_retry_mutex);
				auto& count = m_retry_counts[url];
				if (count < MaxRetries)
				{
					count++;
					log().warn("Retry {}/{} for {}: {}", count, MaxRetries, url, error_msg);
					cleanup();
					QTimer::singleShot(1000 * count, this, [this, url, on_done, on_progress] {
						get(url, on_done, on_progress);
					});
					return;
				}
			}

			log().error("Network error (max retries exceeded): {}", error_msg);
			log().error("URL: {}", url);
			on_done(std::unexpected(error_msg));
			return cleanup();
		}

		auto content_length = response->header(QNetworkRequest::ContentLengthHeader).toLongLong();
		if (content_length > MaxDownloadSize)
		{
			log().error("Download too large: {} bytes (max {})", content_length, MaxDownloadSize);
			on_done(std::unexpected("Download exceeds size limit: " + url));
			return cleanup();
		}

		auto full_url = response->url().toString().toStdString();
		auto data = response->readAll().toStdString();

		if (static_cast<std::int64_t>(data.size()) > MaxDownloadSize)
		{
			log().error("Downloaded data too large: {} bytes", data.size());
			on_done(std::unexpected("Downloaded data exceeds size limit: " + url));
			return cleanup();
		}

		on_done(std::pair{ full_url, data });
		cleanup();
	}

	static void on_ssl_errors(QList<QSslError> const& errors)
	{
		for (auto const& e : errors)
		{
			log().warn("SSL error: {}", e.errorString().toStdString());
		}
	}

public:
	void get(std::string_view url, OnNetDone on_done, OnNetProgress on_progress = {})
	{
		auto url_str = std::string(url);

		if (!is_https(url))
		{
			on_done(std::unexpected("HTTPS required, got: " + url_str));
			return;
		}

		auto request = QNetworkRequest{ QString::fromUtf8(url.data(), static_cast<int>(url.size())) };
		request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
			QNetworkRequest::NoLessSafeRedirectPolicy);
		request.setTransferTimeout(RequestTimeoutMs);

		auto reply = m_network.get(request);
		if (!reply)
		{
			on_done(std::unexpected("Failed to create network request for: " + url_str));
			return;
		}

		connect(reply, &QNetworkReply::finished, this,
			[this, reply, url_str, on_done, on_progress] {
				on_finished(reply, url_str, on_done, on_progress);
			});

		connect(reply, &QNetworkReply::sslErrors, this, &NetImpl::on_ssl_errors);

		if (!on_progress)
		{
			return;
		}

		connect(reply, &QNetworkReply::downloadProgress, this,
			[on_progress, url_str](std::int64_t received, std::int64_t total) {
				on_progress(url_str, received, total);
			});
	}

	void get_all(std::vector<std::string> const& urls, OnNetDone on_done, OnNetProgress on_progress = {})
	{
		for (auto const& url : urls)
			get(url, on_done, on_progress);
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

void Updater::check_for_updates(OnCheckDone on_done)
{
	auto notify = on_done ? std::move(on_done) : OnCheckDone{[](CheckResult){}};

	m_patch_list.clear();
	m_update_queue.clear();

	m_net->get(m_settings->patch_url, [this, notify](NetResult result) {
		if (!result)
		{
			return notify(std::unexpected(result.error()));
		}

		try
		{
			auto stream = std::istringstream{ result->second, std::ios::binary };
			auto patches = JsonSerializer::deserialize<ServerPatchList>(stream);
			m_patch_list.swap(patches.patch_list);
			compare_files_hash();
			notify(!m_update_queue.empty());
		}
		catch (std::exception const& e)
		{
			log().error("Failed to parse patch list: {}", e.what());
			notify(std::unexpected(std::string(e.what())));
		}
	});
}

void Updater::begin_update(OnUpdateProgress on_progress, OnUpdateDone on_done)
{
	if (m_update_queue.empty() && !m_patch_list.empty())
	{
		compare_files_hash();
	}

	if (m_update_queue.empty())
	{
		return on_done({});
	}

	auto estimated_size = static_cast<std::uintmax_t>(m_update_queue.size()) * MaxDownloadSize * 2;
	auto available = get_available_disk_space();
	if (available > 0 && available < estimated_size)
	{
		log().error("Insufficient disk space: {} available, {} estimated needed", available, estimated_size);
		return on_done(std::unexpected("Insufficient disk space for update"));
	}

	try
	{
		backup_files(m_update_queue);
	}
	catch (std::exception const& e)
	{
		return on_done(std::unexpected(std::string(e.what())));
	}

	auto base_url = get_base_url(m_settings->patch_url);
	auto urls = build_download_urls(base_url, m_update_queue);

	auto ctx = std::make_shared<DownloadContext>(
		m_update_queue,
		urls,
		m_patch_list,
		on_progress,
		on_done
	);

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
		if (!is_safe_path(file_name))
		{
			log().error("Unsafe path rejected: {}", file_name);
			continue;
		}

		auto file = QFile{ QString::fromStdString(file_name) };

		if (!file.exists())
		{
			m_update_queue.push_back(file_name);
			continue;
		}

		if (!file.open(QFile::ReadOnly))
		{
			log().warn("Can't read file, queuing for update: {}", file_name);
			m_update_queue.push_back(file_name);
			continue;
		}

		auto hash = QCryptographicHash{ QCryptographicHash::Sha256 };
		if (!hash.addData(&file))
		{
			log().warn("Failed to hash, queuing for update: {}", file_name);
			m_update_queue.push_back(file_name);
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

void Updater::backup_files(std::vector<std::string> const& files)
{
	namespace fs = std::filesystem;

	for (auto const& file : files)
	{
		if (!fs::exists(file))
		{
			continue;
		}

		auto backup_path = fs::path(BackupPath) / file;
		if (backup_path.has_parent_path())
		{
			fs::create_directories(backup_path.parent_path());
		}

		std::error_code ec;
		fs::rename(file, backup_path, ec);
		if (ec)
		{
			throw std::runtime_error("Failed to backup " + file + ": " + ec.message());
		}
	}
}
