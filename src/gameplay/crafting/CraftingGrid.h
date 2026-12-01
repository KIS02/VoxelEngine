#pragma once

#include <array>
#include <optional>
#include <stdexcept>
#include <cstdint>
#include <vector>
#include <utility>

#include "gameplay/crafting/RecipeRegistry.h"
#include "gameplay/items/Inventory.h"
#include "gameplay/items/InventoryCursor.h"
#include "gameplay/items/WorldItems.h"


namespace ve
{
    enum class CursorReturnOrder { BeforeIngredients, AfterIngredients };

    class CraftingGrid {
        private:
            Inventory slots_;
            RecipeRegistry recipes_{};
            int width_ = 2;

        public:
            explicit CraftingGrid( const ItemRegistry& items ) : slots_(items, 9, 9) { }

            const Inventory& slots() const { return slots_; }
            Inventory& slots() { return slots_; }
            const RecipeRegistry& recipes() const { return recipes_; }
            RecipeRegistry& recipes() { return recipes_; }
            int width() const { return width_; }

            void setWorkbench( bool enabled ) {
                if (width_ == (enabled ? 3 : 2))
                    return;
                for (int i = 0; i < 9; ++i) {
                    if (slots_.at(i))
                        throw std::logic_error("Clear crafting input before changing workstation");
                }
                width_ = enabled ? 3 : 2;
            }

            std::optional<ItemStack> preview() const {
                std::array<std::optional<ItemStack>, 9> grid{};
                for (int i = 0; i < width_ * width_; ++i)
                    grid[i] = slots_.at(static_cast<std::size_t>(i));
                return recipes_.match(grid, width_);
            }

            bool craft( Inventory& inventory ) {
                const auto output = preview();
                if (!output)
                    return false;

                // Copy the inventory to guarantee that a full output never consumes ingredients.
                Inventory destination = inventory;
                if (destination.insert(*output) != 0)
                    return false;

                for (int i = 0; i < width_ * width_; ++i) {
                    if (slots_.at(static_cast<std::size_t>(i)))
                        slots_.remove(static_cast<std::size_t>(i), 1);
                }
                // Inventory copies retain the same non-owning registry pointer.
                inventory = std::move(destination);
                return true;
            }

            // Stage inventory changes and roll back drops if any stack cannot be returned.
            void putAway( Inventory& inventory, WorldItems& world, const Vec3& position,
                          InventoryCursor* cursor = nullptr,
                          CursorReturnOrder order = CursorReturnOrder::BeforeIngredients ) {
                std::size_t firstInput = 0;
                while (firstInput < slots_.size() && !slots_.at(firstInput))
                    ++firstInput;
                if ((!cursor || !cursor->carried()) && firstInput == slots_.size())
                    return;

                Inventory destination = inventory;
                std::vector<std::uint64_t> spawned;
                spawned.reserve(slots_.size() + 1);
                const auto returnStack = [&]( ItemStack stack ) {
                    stack.count = destination.insert(stack);
                    if (stack.count != 0)
                        spawned.push_back(world.spawn(std::move(stack), position));
                };
                try {
                    if (cursor && cursor->carried() && order == CursorReturnOrder::BeforeIngredients)
                        returnStack(*cursor->carried());
                    for (std::size_t i = firstInput; i < slots_.size(); ++i) {
                        if (slots_.at(i))
                            returnStack(*slots_.at(i));
                    }
                    if (cursor && cursor->carried() && order == CursorReturnOrder::AfterIngredients)
                        returnStack(*cursor->carried());
                } catch (...) {
                    for (std::uint64_t id : spawned)
                        world.remove(id);
                    throw;
                }

                inventory = std::move(destination);
                for (std::size_t i = 0; i < slots_.size(); ++i)
                    slots_.set(i, std::nullopt);
                if (cursor)
                    cursor->restore(std::nullopt);
            }
    };
}
