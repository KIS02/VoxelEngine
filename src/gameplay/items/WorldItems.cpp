#include "gameplay/items/WorldItems.h"

#include "voxel/chunk/VoxelStorage.h"

namespace ve
{
    namespace
    {
        void fall( WorldItem& item, const VoxelStorage& terrain, float dt ) {
            constexpr float Gravity = 18.0f;
            constexpr float TerminalSpeed = 12.0f;
            item.fallSpeed = std::min(TerminalSpeed, item.fallSpeed + Gravity * dt);
            const float distance = std::min(1.0f, item.fallSpeed * dt);
            const double bottom = static_cast<double>(item.position.y) - WorldItem::HalfExtent;
            const double x = std::floor(item.position.x);
            const double z = std::floor(item.position.z);
            const double topCell = std::floor(bottom);
            const double endCell = std::floor(bottom - distance);
            constexpr double Minimum = std::numeric_limits<int>::min() + 1.0;
            constexpr double Maximum = std::numeric_limits<int>::max() - 1.0;
            if (x < Minimum || x > Maximum || z < Minimum || z > Maximum ||
                endCell < Minimum || topCell > Maximum)
                return;

            for (int y = static_cast<int>(topCell); y >= static_cast<int>(endCell); --y) {
                const WorldBlockPosition cell{ static_cast<int>(x), y, static_cast<int>(z) };
                if (!terrain.findChunk(worldToChunkLocation(cell).chunk)) {
                    item.fallSpeed = 0.0f;
                    return;
                }
                if (isSolid(terrain.blockAt(cell))) {
                    item.position.y = static_cast<float>(y + 1) + WorldItem::HalfExtent;
                    item.fallSpeed = 0.0f;
                    return;
                }
            }
            item.position.y -= distance;
        }
    }

    std::vector<ItemStack> WorldItems::advance( float dt, const Vec3& playerEye, Inventory& inventory,
                                               bool canCollect, const VoxelStorage* terrain, float eyeHeight ) {
        if (!std::isfinite(dt) || dt < 0.0f)
            throw std::invalid_argument("Invalid item tick duration");
        if (!std::isfinite(eyeHeight) || eyeHeight < 0.0f)
            throw std::invalid_argument("Invalid pickup eye height");

        std::vector<ItemStack> collected;
        for (auto& item : drops_) {
            if (terrain && dt > 0.0f)
                fall(item, *terrain, dt);
            item.pickupDelay = std::max(0.0f, item.pickupDelay - dt);
            if (!canCollect || item.pickupDelay > 0.0f)
                continue;

            const Vec3 delta = item.position - playerEye;
            const float vertical = delta.y - std::clamp(delta.y, -eyeHeight, 0.0f);
            if (delta.x * delta.x + vertical * vertical + delta.z * delta.z > 2.25f)
                continue;
            const std::uint16_t before = item.stack.count;
            item.stack.count = inventory.insert(item.stack);
            if (item.stack.count < before)
                collected.push_back(ItemStack{ item.stack.id,
                    static_cast<std::uint16_t>(before - item.stack.count), item.stack.metadata });
        }
        std::erase_if(drops_, []( const WorldItem& item ) { return item.stack.count == 0; });
        return collected;
    }
}
