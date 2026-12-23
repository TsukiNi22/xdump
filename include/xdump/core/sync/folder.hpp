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
##  @file folder.hpp

File Description:
##  Folder sync: the profile kept the same as another folder, from what the last sync left on both sides
\**************************************************************/
#ifndef XDUMP_FOLDER_H
    #define XDUMP_FOLDER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>        // _nodiscard
    #include "../safety/secrets.hpp"  // xdump::safety::Finding
    #include <filesystem>             // std::filesystem::path
    #include <cstddef>                // std::size_t
    #include <vector>                 // std::vector

namespace xdump::sync { // namespace start
//----------------------------------------------------------------//
/* ENUM */

enum class Direction {
    Push, // the profile to the folder
    Pull, // the folder to the profile
};

// The side winning when a file changed on both
enum class Keep {
    Neither,
    Local,
    Remote,
};

//----------------------------------------------------------------//
/* STRUCT */

struct FolderPair {
    std::filesystem::path local;  // the profile
    std::filesystem::path remote; // the folder it is kept the same as
    std::filesystem::path state;  // of xdump: what the last sync left is kept there
};

struct Change {
    std::filesystem::path file; // relative to both folders
    bool removal = false;
};

struct FolderReview {
    xdump::sync::Direction direction = xdump::sync::Direction::Push;
    std::vector<xdump::sync::Change> changes;
    std::vector<std::filesystem::path> conflicts;  // changed on both sides, no side chosen
    std::vector<std::filesystem::path> kept;       // conflicts won by the side written to
    std::vector<xdump::safety::Finding> findings;  // files left out: links, secrets
    std::size_t waiting = 0;                       // files for the other direction
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// What a sync would write, nothing is written.
// Throws InvalidArgument: a folder neither empty nor a profile, or one inside the other
_nodiscard xdump::sync::FolderReview review_folder(const xdump::sync::FolderPair& pair, const xdump::sync::Direction direction,
    const xdump::sync::Keep keep = xdump::sync::Keep::Neither);

// Writes what the review gave and remembers the state of both sides. The files replaced are kept in
// <state>/sync/replaced until the next sync. Returns the files written or removed.
// Throws InvalidAction: conflicts left; Read and Write
std::size_t apply_folder(const xdump::sync::FolderPair& pair, const xdump::sync::FolderReview& review);

} // namespace end
#endif /* XDUMP_FOLDER_H */
