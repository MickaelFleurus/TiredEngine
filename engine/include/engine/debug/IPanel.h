#pragma once

namespace Debug {
class IPanel {
public:
    virtual ~IPanel() = default;

    virtual const char* GetName() const = 0;
    virtual void Draw() = 0;

    bool mVisible = true;
};
} // namespace Debug
