
#pragma once

#include <cstdint>
#include <memory>
#include <optional>

#include "assets/block/VoxelMaterialLibrary.h"
#include "input/ApplicationInput.h"
#include "input/MouseTracker.h"
#include "scene/entity/EntityRegistry.h"
#include "render/color/ToneMapping.h"
#include "render/frame/ShadingModel.h"
#include "scene/object/SceneObjectRegistry.h"
#include "voxel/ray/VoxelRaycaster.h"


namespace ve
{
    class Camera;
    class VoxelWorld;
    struct UIFrameData;
    struct SkyLut;

    class Scene {
        private:
            SceneObjectRegistry objects_;
            EntityRegistry entities_;

        public:
            virtual ~Scene() = default;
            Scene( const Scene& ) = delete;
            Scene& operator=( const Scene& ) = delete;
            Scene( Scene&& ) = delete;
            Scene& operator=( Scene&& ) = delete;

            SceneObjectRegistry& objects();
            const SceneObjectRegistry& objects() const;
            EntityRegistry& entities();
            const EntityRegistry& entities() const;
            bool removeObject( SceneObjectId id );

            virtual Camera& camera() = 0;
            virtual const Camera& camera() const = 0;

            virtual ShadingModel shadingModel() const {
                return ShadingModel::BlinnPhong;
            }

            virtual std::uint8_t voxelTextureSetIndex() const {
                return 0;
            }

            virtual ToneMappingSettings toneMappingSettings() const {
                return ToneMappingSettings{};
            }

            virtual std::uint64_t voxelMaterialId() const;

            virtual std::uint64_t voxelMaterialId( BlockMaterialKey ) const {
                return voxelMaterialId();
            }

            virtual VoxelWorld* voxelWorld();
            virtual const VoxelWorld* voxelWorld() const;
            virtual std::optional<VoxelRaycastHit> selectedBlock() const;
            virtual std::shared_ptr<const SkyLut> skyLut() const { return {}; }

            virtual bool gameplayHudWithoutCapture() const { return false; }
            virtual void appendGameplayHud( UIFrameData&, int, int ) const { }

            virtual void update( float deltaTime, bool cursorCaptured,
                                 const MouseDelta& delta, const InputActions& actions ) = 0;

        protected:
            Scene() = default;
    };
}
