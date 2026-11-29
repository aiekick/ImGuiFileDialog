#pragma once

#include <ImGuiFileDialog/ImGuiFileDialog.h>

class CustomDrawReadOnlyCheckBoxFileDialog : public ImGuiFileDialog {
private:
    bool m_readOnly = false;

public:
    static CustomDrawReadOnlyCheckBoxFileDialog* Instance(CustomDrawReadOnlyCheckBoxFileDialog* apCopy = nullptr, bool aForce = false);

public:
    void openDialog(const std::string& aKey, const std::string& aTitle, const char* aFilters, const IGFD::FileDialogConfig& aConfig) override;
    bool isReadOnly() const;

protected:
    bool m_drawFooter() override;
};

class DemoDialog {
private:
    bool m_showDemoWindow = true;
    ImGuiFileDialog m_fileDialog2;
    ImGuiFileDialog m_fileDialogEmbedded3;
    ImGuiFileDialog* m_cFileDialogPtr = nullptr;
    CustomDrawReadOnlyCheckBoxFileDialog m_customFileDialog;

public:
    ImVec4 clearColor = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);

public:
    void init(const float& aFontSize);
    void display(const ImVec4& aDisplayRect);
    void manageGPU();
    void unit();
    std::vector<std::pair<std::string, ImGuiFileDialog*> > getDialogs();  // every dialog of the demo, by a name
};