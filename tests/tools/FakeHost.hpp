/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author TsukiNi

File Name:
##  @file FakeHost.hpp

File Description:
##  A fedora computer in memory: what is installed, enabled, and every command asked
\**************************************************************/
#ifndef XDUMP_FAKEHOST_H
    #define XDUMP_FAKEHOST_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "xdump/core/host/IHost.hpp"    // xdump::host::IHost
    #include <system_error>                 // std::error_code
    #include <filesystem>                   // std::filesystem::copy_file
    #include <algorithm>                    // std::find
    #include <utility>                      // std::pair
    #include <string>                       // std::string
    #include <vector>                       // std::vector
    #include <map>                          // std::map
    #include <set>                          // std::set

namespace tests::tools { // namespace start
//----------------------------------------------------------------//
/* CLASS */

class FakeHost: public xdump::host::IHost {
    private:
        // ------------ Function ---------- //
        _nodiscard inline static std::string joined_(const std::vector<std::string>& command)
        {
            std::string text;

            for (const std::string& word: command)
                text += (text.empty() ? "" : " ") + word;
            return text;
        };

        // gsettings and dconf: the key is "schema key", or the dconf path
        inline void write_settings_(const std::vector<std::string>& command)
        {
            if (command[0] == "dconf") {
                if (command[1] == "write") this->settings[command[2]] = command[3];
                else (void)this->settings.erase(command[2]);
            } else if (command[1] == "set")
                this->settings[command[2] + " " + command[3]] = command[4];
            else if (command[1] == "reset")
                (void)this->settings.erase(command[2] + " " + command[3]);
            else if (command[1] == "reset-recursively")
                (void)std::erase_if(this->settings, [&command](const std::pair<const std::string, std::string>& setting) {
                    return setting.first.starts_with(command[2] + " ");
                });
        };

        // An unknown key fails, except in a shortcut: its schema gives empty strings
        _nodiscard inline x::app::CommandResult read_settings_(const std::vector<std::string>& command) const
        {
            const bool dconf = command[0] == "dconf";
            const auto it = this->settings.find(dconf ? command[2] : command[2] + " " + command[3]);

            if (it != this->settings.end()) return {0, it->second + "\n", false, false};
            if (dconf) return {0, "", false, false};
            if (command[2].find("custom-keybinding:") != std::string::npos) return {0, "''\n", false, false};
            return {1, "", false, false};
        };

        // install, cp and mkdir of the steps run as root: done in the folders of the test
        inline static void write_files_(const std::vector<std::string>& command)
        {
            const std::filesystem::path target = command.back();
            std::error_code error;

            if (command[0] == "mkdir")
                (void)std::filesystem::create_directories(target, error);
            else {
                (void)std::filesystem::create_directories(target.parent_path(), error);
                (void)std::filesystem::copy_file(command[command.size() - 2], target, std::filesystem::copy_options::overwrite_existing, error);
            }
        };

        // dnf, flatpak and systemctl: their effect on the sets
        inline void apply_(const std::vector<std::string>& command)
        {
            if (command.size() < 2) return;
            const std::string& program = command[0];
            if (program == "install" || program == "cp" || program == "mkdir") this->write_files_(command);
            else if (program == "gsettings" || program == "dconf") this->write_settings_(command);
            else if (program == "dnf" && command.size() > 3) {
                for (std::size_t i = 3; i < command.size(); ++i) {
                    if (command[1] == "install") (void)this->installed.insert(command[i]);
                    else (void)this->installed.erase(command[i]);
                }
            } else if (program == "flatpak" && command[1] == "install")
                (void)this->flatpaks.insert(command.back());
            else if (program == "flatpak" && command[1] == "uninstall")
                (void)this->flatpaks.erase(command.back());
            else if (program == "systemctl") {
                if (std::find(command.begin(), command.end(), "enable") != command.end()) (void)this->enabled.insert(command.back());
                if (std::find(command.begin(), command.end(), "disable") != command.end()) (void)this->enabled.erase(command.back());
            }
        };

    public:
        std::set<std::string> installed;
        std::set<std::string> unknown;  // packages the repositories don't have
        std::set<std::string> flatpaks;
        std::set<std::string> enabled;  // units
        std::set<std::string> userInstalled; // packages asked for, for the capture
        std::set<std::string> userUnits;     // units the user enabled, for the capture
        std::map<std::string, std::string> settings; // of the desktop, values as gsettings prints them
        std::vector<std::string> ran;   // commands that change something, "root: " in front of the root ones
        std::vector<std::string> queried; // commands asked without changing anything
        std::vector<std::pair<std::string, x::app::CommandResult>> answers; // of query: the first whose text the command holds
        std::string failing;            // a command holding this text fails
        int statusCode = 1;             // of status.sh
        bool refuse = false;            // the password of root is not given

        // ------------ Function ---------- //
        _nodiscard inline x::app::CommandResult query(const std::vector<std::string>& command) override
        {
            x::app::CommandResult result{0, "", false, false};
            const std::string text = this->joined_(command);

            this->queried.push_back(text);
            for (const auto &[part, answer]: this->answers)
                if (text.find(part) != std::string::npos) return answer;
            if (command[0] == "gsettings" || command[0] == "dconf") return this->read_settings_(command);
            if (text.find("--userinstalled") != std::string::npos) {
                for (const std::string& name: this->userInstalled)
                    result.output += name + "\n";
            } else if (text.find("list-unit-files") != std::string::npos) {
                for (const std::string& name: this->userUnits)
                    result.output += name + " enabled enabled\n";
            } else if (command[0] == "rpm") {
                for (const std::string& name: this->installed)
                    result.output += name + "\n";
            } else if (command[0] == "dnf") {
                for (std::size_t i = 5; i < command.size(); ++i)
                    if (!this->unknown.contains(command[i])) result.output += command[i] + "\n";
            } else if (command[0] == "flatpak") {
                for (const std::string& name: this->flatpaks)
                    result.output += name + "\n";
            } else if (command[0] == "systemctl") {
                const bool on = this->enabled.contains(command.back());
                result = {on ? 0 : 1, on ? "enabled\n" : "disabled\n", false, false};
            } else if (text.ends_with("status.sh"))
                result.code = this->statusCode;
            return result;
        };

        _nodiscard inline x::app::CommandResult run(const std::vector<std::string>& command, const x::app::OutputLine& line) override
        {
            const std::string text = this->joined_(command);

            this->ran.push_back(text);
            if (line) line("ran");
            if (!this->failing.empty() && text.find(this->failing) != std::string::npos) return {1, "", false, false};
            this->apply_(command);
            return {0, "", false, false};
        };

        _nodiscard inline x::app::PrivilegedResult elevate(const std::vector<std::string>& command, const x::app::OutputLine& line) override
        {
            const std::string text = this->joined_(command);

            if (this->refuse) return {-1, true, ""};
            this->ran.push_back("root: " + text);
            if (line) line("ran as root");
            if (!this->failing.empty() && text.find(this->failing) != std::string::npos) return {1, false, ""};
            this->apply_(command);
            return {0, false, ""};
        };

        // A command asked holding the text
        _nodiscard inline bool looked(const std::string& text) const
        {
            for (const std::string& command: this->queried)
                if (command.find(text) != std::string::npos) return true;
            return false;
        };

        // A command ran holding the text
        _nodiscard inline bool asked(const std::string& text) const
        {
            for (const std::string& command: this->ran)
                if (command.find(text) != std::string::npos) return true;
            return false;
        };
};

} // namespace end
#endif /* XDUMP_FAKEHOST_H */
