#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include <span>

namespace shelf {
struct Target { std::string_view id, name, core, status, graphics; };
std::span<const Target> targets() noexcept;
const Target* target(std::string_view id) noexcept;
enum class Route { unknown_system, unsupported_format, inspect_container, inspect_descriptor, inspect_identity, source_only, metadata_only, adapter_required, ready };
struct Game { std::string system, id, title, path, cover; bool favourite{}; std::string description, description_locale; };
enum class Layout : std::uint8_t { bookshelf, grid, coverflow, cinematic, classic, minimal, system_style, modern };
enum class Profile : std::uint8_t { original, enhanced };
enum class Command : std::uint8_t { left, right, previous_system, next_system, inspect, back, favourite, change_layout, change_profile };
struct Evidence { bool container{}, descriptor{}, identity{}, runtime_adapter{}, runtime_verified{}; };
Route classify(const Game&, Evidence={}) noexcept;
std::string_view route_label(Route) noexcept;
struct ParseReport { std::vector<Game> games; std::size_t rejected{}; bool truncated{}; };
// TSV fields: system, stable id, title, local path, optional front cover. No content is opened.
ParseReport parse_catalog(std::string_view text, std::size_t limit=100000);
void apply_metadata(std::vector<Game>&, std::string_view tsv, std::string_view locale);
class Library {
public:
 explicit Library(std::vector<Game> games={});
 void command(Command);
 void filter(std::string_view text);
 void select_system(std::string_view id);
 void set_favourites_only(bool);
 [[nodiscard]] const Game* selected() const noexcept;
 [[nodiscard]] std::span<const std::size_t> visible() const noexcept { return visible_; }
 [[nodiscard]] std::span<const Game> games() const noexcept { return games_; }
 [[nodiscard]] std::size_t index() const noexcept { return index_; }
 [[nodiscard]] std::string_view system() const noexcept;
 [[nodiscard]] Layout layout() const noexcept { return layout_; }
 [[nodiscard]] Profile profile() const noexcept { return profile_; }
 [[nodiscard]] bool inspecting() const noexcept { return inspecting_; }
 [[nodiscard]] bool favourites_only() const noexcept { return favourites_only_; }
private:
 void rebuild();
 std::vector<Game> games_;
 std::vector<std::size_t> visible_;
 std::vector<std::string> systems_;
 std::string query_;
 std::size_t index_{}, system_index_{};
 Layout layout_{Layout::bookshelf}; Profile profile_{Profile::original};
 bool inspecting_{}, favourites_only_{};
};
struct Adapter {
 std::string_view system;
 bool verified{}; // Explicit opt-in; cross-built is not runtime verification.
 int (*run)(const Game&, Profile, void*){};
 void* state{};
};
struct SessionResult { Route route{Route::adapter_required}; int exit_code{-1}; };
class Launcher {
 bool running_{};
public:
 SessionResult launch(const Game&, Profile, Evidence, std::span<const Adapter>);
};
}
