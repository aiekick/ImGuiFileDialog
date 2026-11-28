#pragma once

#include <ImGuiFileDialog/ImGuiFileDialog.h>

class CustomDrawReadOnlyCheckBoxFileDialog : public ImGuiFileDialog {
private:
    bool m_ReadOnly = false;

public:
    static CustomDrawReadOnlyCheckBoxFileDialog* Instance(CustomDrawReadOnlyCheckBoxFileDialog* apCopy = nullptr, bool aForce = false);

public:
    void OpenDialog(const std::string& aKey, const std::string& aTitle, const char* aFilters, const IGFD::FileDialogConfig& aConfig) override;
    bool isReadOnly() const;

protected:
    bool m_DrawFooter() override;
};

class DemoDialog {
private:
    bool show_demo_window = true;
    ImGuiFileDialog fileDialog2;
    ImGuiFileDialog fileDialogEmbedded3;
    ImGuiFileDialog* cFileDialogPtr = nullptr;
    CustomDrawReadOnlyCheckBoxFileDialog customFileDialog;

public:
    ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);

public:
    void init(const float& aFontSize);
    void display(const ImVec4& aDisplayRect);
    void manageGPU();
    void unit();
};