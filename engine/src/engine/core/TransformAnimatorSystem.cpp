#include "engine/core/TransformAnimatorSystem.h"

#include <cmath>

#include "engine/component/ComponentManager2.h"
#include "engine/component/TransformAnimatorComponent.h"

namespace Core {

void AdvanceTransformAnimator(Component::STransformAnimator& animator,
                              float deltaTime) {
    const float duration = GetDuration(animator.tracks);
    if (!animator.playing || duration <= 0.0f) {
        return;
    }
    animator.time += deltaTime * animator.speed;
    if (animator.playback == EPlayback::Once) {
        if (animator.time >= duration || animator.time <= 0.0f) {
            animator.time = std::clamp(animator.time, 0.0f, duration);
            animator.playing = false;
            animator.finished = true;
        }
        return;
    }
    const float period =
        animator.playback == EPlayback::PingPong ? 2.0f * duration : duration;
    animator.time = std::fmod(animator.time, period);
    if (animator.time < 0.0f) {
        animator.time += period;
    }
}

void UpdateTransformAnimations(Component::CManager& components,
                               float deltaTime) {
    auto& animators = components.GetPool<Component::STransformAnimator>();
    auto& locals = components.GetPool<Component::SLocalTransform>();
    for (std::size_t index = 0; index < animators.Size(); ++index) {
        const SEntity entity = animators.GetEntity(index);
        if (!locals.Has(entity)) {
            continue;
        }
        Component::SLocalTransform result;
        animators.Update(entity, [&](Component::STransformAnimator& animator) {
            if (!animator.rest) {
                animator.rest = locals.Get(entity);
            }
            AdvanceTransformAnimator(animator, deltaTime);
            const float time = GetSampleTime(animator.playback, animator.time,
                                             GetDuration(animator.tracks));
            result = ApplyTracks(animator.tracks, *animator.rest,
                                 animator.relative, time);
        });
        locals.Update(
            entity, [&](Component::SLocalTransform& local) { local = result; });
    }
}

void RestartTransformAnimation(Component::CManager& components,
                               SEntity entity) {
    auto& animators = components.GetPool<Component::STransformAnimator>();
    if (!animators.Has(entity)) {
        return;
    }
    animators.Update(entity, [](Component::STransformAnimator& animator) {
        animator.time = 0.0f;
        animator.finished = false;
        animator.playing = true;
    });
}

} // namespace Core
