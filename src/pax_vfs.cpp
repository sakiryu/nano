#include "pax_vfs.h"

#include "quazip.h"
#include "quazipfile.h"

#include <QWebEngineUrlScheme>
#include <QWebEngineUrlSchemeHandler>
#include <QWebEngineUrlRequestJob>
#include <QWebEngineProfile>
#include <QBuffer>

#include <algorithm>
#include <cctype>
#include <ranges>
#include <string_view>
#include <unordered_map>
#include <unordered_set>

namespace
{
    static struct PaxSchemeRegistrar
    {
        PaxSchemeRegistrar()
        {
            QWebEngineUrlScheme scheme("pax");
            scheme.setFlags(QWebEngineUrlScheme::SecureScheme |
                            QWebEngineUrlScheme::LocalAccessAllowed);
            QWebEngineUrlScheme::registerScheme(scheme);
        }
    } s_pax_scheme_registrar;

    std::string_view get_mime_type(std::string_view extension)
    {
        static const std::unordered_map<std::string_view, std::string_view> mime_types = {
            {"png", "image/png"},
            {"jpg", "image/jpeg"},
            {"jpeg", "image/jpeg"},
            {"gif", "image/gif"},
            {"svg", "image/svg+xml"},
            {"webp", "image/webp"},
            {"css", "text/css"},
            {"js", "application/javascript"},
            {"json", "application/json"},
            {"html", "text/html"},
            {"htm", "text/html"},
            {"txt", "text/plain"},
            {"xml", "application/xml"},
            {"woff", "font/woff"},
            {"woff2", "font/woff2"},
            {"ttf", "font/ttf"},
            {"otf", "font/otf"}
        };

        auto it = mime_types.find(extension);
        return it != mime_types.end() ? it->second : "application/octet-stream";
    }

    std::string get_extension(std::string_view path)
    {
        auto pos = path.rfind('.');
        if (pos == std::string_view::npos || pos == path.length() - 1)
        {
            return {};
        }

        std::string ext(path.substr(pos + 1));
        std::ranges::transform(ext, ext.begin(), [](unsigned char c) { return std::tolower(c); });
        return ext;
    }

    class PaxSchemeHandler : public QWebEngineUrlSchemeHandler
    {
    public:
        explicit PaxSchemeHandler(IVfsPtr vfs) : m_vfs(std::move(vfs)){}

        void requestStarted(QWebEngineUrlRequestJob* request) override
        {
            auto path = request->requestUrl().path();
            if (path.startsWith('/'))
            {
                path = path.mid(1);
            }

            auto file_path = path.toStdString();
            auto file_data = m_vfs->read(file_path);
            if (!file_data)
            {
                return request->fail(QWebEngineUrlRequestJob::UrlNotFound);
            }

            auto buffer = new QBuffer();
            buffer->setData(QByteArray(file_data->data(), static_cast<int>(file_data->size())));
            buffer->open(QIODevice::ReadOnly);

            auto mime = std::string(get_mime_type(get_extension(file_path)));
            request->reply(QByteArray::fromStdString(mime), buffer);
        }
    private:
        IVfsPtr m_vfs;
    };
}

void install_pax_scheme_handler(IVfsPtr vfs)
{
    if (!vfs) return;
    auto handler = new PaxSchemeHandler(std::move(vfs));
    QWebEngineProfile::defaultProfile()->installUrlSchemeHandler("pax", handler);
}

class PaxVfs::Impl
{
public:
    std::string password;
    std::unique_ptr<QuaZip> archive;
    std::unordered_set<std::string> file_index;
};

PaxVfs::PaxVfs(std::string password)
    : m_impl{std::make_unique<Impl>()}
{
    m_impl->password = std::move(password);
}

PaxVfs::~PaxVfs()
{
    unmount();
}

bool PaxVfs::mount(std::string_view archive_path)
{
    unmount();

    m_impl->archive = std::make_unique<QuaZip>(
        QString::fromUtf8(archive_path.data(),
        static_cast<int>(archive_path.size()))
    );

    if (!m_impl->archive->open(QuaZip::mdUnzip))
    {
        return m_impl->archive.reset(), false;
    }

    for (bool ok = m_impl->archive->goToFirstFile(); ok; ok = m_impl->archive->goToNextFile())
    {
        if (auto name = m_impl->archive->getCurrentFileName(); !name.isEmpty())
        {
            m_impl->file_index.insert(name.toStdString());
        }
    }

    if (m_impl->archive->getZipError() != UNZ_OK && m_impl->file_index.empty())
    {
        return m_impl->archive->close(),
            m_impl->archive.reset(),
            false;
    }

    return true;
}

void PaxVfs::unmount()
{
    if (m_impl->archive && m_impl->archive->isOpen())
    {
        m_impl->archive->close();
    }
    m_impl->archive.reset();
    m_impl->file_index.clear();
}

bool PaxVfs::is_mounted() const
{
    return m_impl->archive && m_impl->archive->isOpen();
}

std::vector<std::string> PaxVfs::list_files() const
{
    return { m_impl->file_index.begin(), m_impl->file_index.end() };
}

bool PaxVfs::exists(std::string_view path) const
{
    return m_impl->file_index.contains(std::string(path));
}

std::optional<std::vector<char>> PaxVfs::read(std::string_view path) const
{
    if (!is_mounted() || !exists(path))
    {
        return std::nullopt;
    }

    if (!m_impl->archive->setCurrentFile(QString::fromUtf8(path.data(), static_cast<int>(path.size()))))
    {
        return std::nullopt;
    }

    QuaZipFile file(m_impl->archive.get());
    if (!file.open(QIODevice::ReadOnly, m_impl->password.c_str()))
    {
        return std::nullopt;
    }

    auto bytes = file.readAll();
    return std::vector<char>(bytes.begin(), bytes.end());
}
