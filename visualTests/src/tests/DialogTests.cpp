#include <tests/DialogTests.h>

#include <memory>
#include <iostream>

#include <ImGuiFileDialog/ImGuiFileDialog.h>

#include <imgui_test_engine/imgui_te_context.h>

class IGFDTester {
public:
    static void Init() {
        internalPtr() = std::make_unique<ImGuiFileDialog>();
    }
    static ImGuiFileDialog& Ref() {
        return *internalPtr().get();
    }
    static void Unit() {
        internalPtr().reset();
    }
    static void Reinit() {
        Unit();
        Init();
    }

private:
    static std::unique_ptr<ImGuiFileDialog>& internalPtr() {
        static std::unique_ptr<ImGuiFileDialog> mp_instance;
        return mp_instance;
    }
};

void registerIGFDDialogTests(ImGuiTestEngine* apEngine) {

    ImGuiTest* test = nullptr;

    test = IM_REGISTER_TEST(apEngine, "dialog_tests", "open dialog and resize");
    test->GuiFunc = [](ImGuiTestContext* apCtx) {
        auto& vars = apCtx->GenericVars;
        if (apCtx->IsFirstGuiFrame()) {
            IGFDTester::Reinit();
        }
        ImGui::Begin("Test Window", nullptr, ImGuiWindowFlags_NoSavedSettings);
        if (ImGui::Button("Open Dialog")) {
            IGFD::FileDialogConfig config;
            config.path = SAMPLES_DIRECTORY;
            IGFDTester::Ref().openDialog("test", "Choose a File", ".*", config);
        }
        ImGui::End();
        if (IGFDTester::Ref().display("test", ImGuiWindowFlags_NoSavedSettings)) {
            IGFDTester::Ref().close();
        }
    };
    test->TestFunc = [](ImGuiTestContext* apCtx) {
        auto& vars = apCtx->GenericVars;
        apCtx->SetRef("Test Window");
        apCtx->ItemClick("Open Dialog");
        apCtx->WindowResize("//Choose a File##test", ImVec2(500, 300));
    };

    test = IM_REGISTER_TEST(apEngine, "dialog_tests", "open dialog, resize, select a path and a file");
    test->GuiFunc = [](ImGuiTestContext* apCtx) {
        auto& vars = apCtx->GenericVars;
        if (apCtx->IsFirstGuiFrame()) {
            IGFDTester::Reinit();
        }
        ImGui::Begin("Test Window", nullptr, ImGuiWindowFlags_NoSavedSettings);
        if (ImGui::Button("Open Dialog")) {
            IGFD::FileDialogConfig config;
            config.path = SAMPLES_DIRECTORY "/unicode";
            IGFDTester::Ref().openDialog("test", "Choose a File", ".*", config);
        }
        ImGui::End();
        if (IGFDTester::Ref().display("test", ImGuiWindowFlags_NoSavedSettings, ImVec2(500, 300), ImVec2(1000, 600))) {
            IGFDTester::Ref().close();
        }
    };
    test->TestFunc = [](ImGuiTestContext* apCtx) {
        auto& vars = apCtx->GenericVars;
        apCtx->SetRef("Test Window");
        apCtx->ItemClick("Open Dialog");
        // https://github.com/ocornut/imgui_test_engine/wiki/Named-References#using-windowinfo-to-easily-access-child-windows
        apCtx->SetRef(apCtx->WindowInfo("//Choose a File##test/childContent").Window);
        // https://github.com/ocornut/imgui_test_engine/wiki/Named-References#using-123-to-easily-encode-pushid-integers-in-a-string
        apCtx->ItemClick("$$6/samples");
        apCtx->Yield();
        //std::string path = "//" + std::string(ctx->RefStr)  + "/FileTable";
        //ctx->SetRef(ctx->WindowInfo("//Choose a File##test/childContent/FileTable").Window);
        ImGuiTestItemList lst;
        apCtx->GatherItems(&lst, apCtx->GetRef());
        for (const auto it : lst) {
            std::cout << it.DebugLabel << "\n";
        }
        ImGuiTable* fileTable = ImGui::TableFindByID(apCtx->GetID("FileTable"));
        IM_CHECK(fileTable != nullptr);


    };
}

/*
t = IM_REGISTER_TEST(e, "widgets", "widgets_multiselect_boxselect_2");
    struct BoxSelectTestVars { ImGuiTableFlags TableFlags = ImGuiTableFlags_ScrollY; ImGuiSelectionBasicStorage Selection; bool FrozenHeaders = false; };
    t->SetVarsDataType<BoxSelectTestVars>();
    t->GuiFunc = [](ImGuiTestContext* ctx)
    {
        auto& vars = ctx->GetVars<BoxSelectTestVars>();
        ImGui::SetNextWindowSize(ImVec2(400.0f, 300.0f), ImGuiCond_Appearing);
        ImGui::Begin("Test Window", NULL, ImGuiWindowFlags_NoSavedSettings);
        ImGui::CheckboxFlags("BordersOuter", &vars.TableFlags, ImGuiTableFlags_BordersOuter);
        ImGui::SameLine();
        ImGui::CheckboxFlags("BordersInner", &vars.TableFlags, ImGuiTableFlags_BordersInner);
        if (ImGui::BeginTable("table1", 1, vars.TableFlags))
        {
            auto ms = ImGui::BeginMultiSelect(ImGuiMultiSelectFlags_BoxSelect1d, vars.Selection.Size, 1000);
            vars.Selection.ApplyRequests(ms);
            if (vars.FrozenHeaders)
            {
                ImGui::TableSetupScrollFreeze(0, 1);
                ImGui::TableHeadersRow();
            }
            for (unsigned i = 0; i < 1000; i++)
            {
                char buf[32];
                snprintf(buf, sizeof buf, "Item %03d", i);
                ImGui::SetNextItemSelectionUserData(i);
                ImGui::TableNextColumn();
                ImGui::Selectable(buf, vars.Selection.Contains(i));
            }
            ms = ImGui::EndMultiSelect();
            vars.Selection.ApplyRequests(ms);
            ImGui::EndTable();
        }
        ImGui::End();
    };
    t->TestFunc = [](ImGuiTestContext* ctx)
    {
        auto& vars = ctx->GetVars<BoxSelectTestVars>();
        ImGuiTable* table = ImGui::TableFindByID(ctx->GetID("Test Window/table1"));
        IM_CHECK(table != NULL);

        for (int step = 0; step < 4; step++)
        {
            vars.Selection.clear();
            vars.TableFlags = (step & 1) ? (vars.TableFlags | ImGuiTableFlags_BordersOuter) : (vars.TableFlags & ~ImGuiTableFlags_BordersOuter);
            vars.FrozenHeaders = (step & 2) != 0;

            ctx->SetRef(table->ID);
            ctx->MouseMove("Item 001");
            ctx->MouseDown(ImGuiMouseButton_Left);
            //ctx->SetRef("//$FOCUSED");
            ctx->MouseMoveToPos(ImGui::GetIO().MousePos + ImVec2(0, ctx->GetWindowByRef("//Test Window")->Size.y));
            ctx->SleepNoSkip(1.0f, 0.05f);
            ctx->MouseUp(ImGuiMouseButton_Left);
            IM_CHECK(vars.Selection.Contains(0) == false);
            int first_selected = 1;
            int last_selected = 1;
            for (int n = 1; n < 1000; n++)
            {
                if (vars.Selection.Contains(n) == false)
                    break;
                last_selected = n;
            }
            IM_CHECK(vars.Selection.Size > 1);
            IM_CHECK_EQ(vars.Selection.Size, last_selected - first_selected + 1); // Check no selection gap (#7970)
        }
    };
*/