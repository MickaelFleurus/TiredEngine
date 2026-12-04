#pragma once

namespace Debug {

// An editor window that can be toggled from the "Widgets" menu.
class IWidget {
public:
    virtual ~IWidget() = default;

    virtual const char* GetName() const = 0;
    // Called every frame while visible. Typical body:
    //   if (ImGui::Begin(GetName(), &mVisible)) { ... }
    //   ImGui::End();
    virtual void Render() = 0;

    bool mVisible = false;
};

} // namespace Debug
