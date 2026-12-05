#include "engine/core/TransformAnimatorSystem.h"

#include "engine/component/ComponentManager2.h"
#include "engine/component/TransformAnimatorComponent.h"
#include "engine/core/TransformAnimation.h"

namespace Core {

void UpdateTransformAnimations(Component::CManager& components,
                               const CTransformClipLibrary& clips,
                               float deltaTime) {
    auto& animators = components.GetPool<Component::STransformAnimator>();
    for (std::size_t index = 0; index < animators.Size(); ++index) {
        animators.Update(
            animators.GetEntity(index),
            [&](Component::STransformAnimator& animator) {
                const STransformClip* clip = clips.Find(animator.clip);
                if (!clip) {
                    animator.offset = {};
                    return;
                }
                const float duration = GetDuration(clip->tracks);
                Advance(animator.playback, duration, deltaTime);
                animator.offset = SampleOffset(
                    *clip, GetSampleTime(animator.playback, duration));
            });
    }
}

} // namespace Core
