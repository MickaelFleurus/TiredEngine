#include "engine/core/SpriteAnimationSystem.h"

#include <algorithm>
#include <cmath>

#include "engine/component/ComponentManager2.h"
#include "engine/component/UiComponents.h"
#include "engine/core/SpriteAnimation.h"

namespace Core {

void AdvanceAnimator(Component::SSpriteAnimator& animator,
                     const SAnimationClip& clip, float deltaTime) {
    if (clip.frames.empty()) {
        animator.current.reset();
        return;
    }
    const float duration =
        clip.frameDuration * static_cast<float>(clip.frames.size());
    Advance(animator.playback, duration, deltaTime);
    animator.current = clip.frames[GetFrameIndex(animator, clip)];
}

std::size_t GetFrameIndex(const Component::SSpriteAnimator& animator,
                          const SAnimationClip& clip) {
    if (clip.frames.empty() || clip.frameDuration <= 0.0f) {
        return 0;
    }
    const float duration =
        clip.frameDuration * static_cast<float>(clip.frames.size());
    const float time = GetSampleTime(animator.playback, duration);
    return std::min(static_cast<std::size_t>(time / clip.frameDuration),
                    clip.frames.size() - 1);
}

void UpdateSpriteAnimations(Component::CManager& components,
                            const CAnimationLibrary& animations,
                            float deltaTime) {
    auto& animators = components.GetPool<Component::SSpriteAnimator>();
    for (std::size_t index = 0; index < animators.Size(); ++index) {
        const SEntity entity = animators.GetEntity(index);
        const auto& animator = animators.Get(entity);
        const SAnimationClip* clip =
            animations.FindClip(animator.animation, animator.clip);
        animators.Update(entity, [&](Component::SSpriteAnimator& value) {
            if (clip) {
                AdvanceAnimator(value, *clip, deltaTime);
            } else {
                value.current.reset();
            }
        });
    }
}

void PlayAnimation(Component::CManager& components, SEntity entity,
                   CStringId clip, EPlayback mode) {
    auto& animators = components.GetPool<Component::SSpriteAnimator>();
    if (!animators.Has(entity)) {
        return;
    }
    animators.Update(entity, [&](Component::SSpriteAnimator& animator) {
        if (animator.clip == clip && animator.playback.mode == mode &&
            !animator.playback.finished) {
            animator.playback.playing = true;
            return;
        }
        animator.clip = clip;
        animator.playback.mode = mode;
        Restart(animator.playback);
    });
}

} // namespace Core
