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
    const std::size_t count = clip.frames.size();
    if (animator.playing && clip.frameDuration > 0.0f) {
        const float length = clip.frameDuration * static_cast<float>(count);
        animator.time += deltaTime * animator.speed;
        if (clip.loop) {
            animator.time = std::fmod(animator.time, length);
            if (animator.time < 0.0f) {
                animator.time += length;
            }
        } else if (animator.time >= length || animator.time < 0.0f) {
            animator.time = std::clamp(animator.time, 0.0f, length);
            animator.playing = false;
            animator.finished = true;
        }
        animator.frame =
            static_cast<std::size_t>(animator.time / clip.frameDuration);
    }
    animator.frame = std::min(animator.frame, count - 1);
    animator.current = clip.frames[animator.frame];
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
                   CStringId clip) {
    auto& animators = components.GetPool<Component::SSpriteAnimator>();
    if (!animators.Has(entity)) {
        return;
    }
    animators.Update(entity, [&](Component::SSpriteAnimator& animator) {
        if (animator.clip == clip && !animator.finished) {
            animator.playing = true;
            return;
        }
        animator.clip = clip;
        animator.time = 0.0f;
        animator.frame = 0;
        animator.finished = false;
        animator.playing = true;
    });
}

} // namespace Core
