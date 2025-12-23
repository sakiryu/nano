#pragma once

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

class IVfs
{
public:
    virtual ~IVfs() = default;

    virtual bool mount(std::string_view archive_path) = 0;
    virtual void unmount() = 0;
    virtual bool is_mounted() const = 0;

    virtual std::vector<std::string> list_files() const = 0;
    virtual bool exists(std::string_view path) const = 0;
    virtual std::optional<std::vector<char>> read(std::string_view path) const = 0;
};
using IVfsPtr = std::shared_ptr<IVfs>;

class PaxVfs : public IVfs
{
public:
    explicit PaxVfs(std::string password);
    ~PaxVfs() override;

    bool mount(std::string_view archive_path) override;
    void unmount() override;
    bool is_mounted() const override;

    std::vector<std::string> list_files() const override;
    bool exists(std::string_view path) const override;
    std::optional<std::vector<char>> read(std::string_view path) const override;

private:
    class Impl;
    std::unique_ptr<Impl> m_impl;
};

void install_pax_scheme_handler(IVfsPtr vfs);
