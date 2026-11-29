#include "Test_Places.h"

#include <cassert>
#include <string>
#include <vector>

#include "ImGuiFileDialog/ImGuiFileDialog.h"

#ifdef USE_PLACES_FEATURE

#pragma region Helper

namespace {

// the places of a dialog alone : the data side, no imgui frame
class TestPlaces : public IGFD::PlacesFeature {
public:
    // the group names in their display order
    std::vector<std::string> orderedNames() const {
        std::vector<std::string> names;
        for (const auto& group : m_orderedGroups) {
            const auto groupPtr = group.lock();
            if (groupPtr != nullptr) {
                names.push_back(groupPtr->name);
            }
        }
        return names;
    }

    // "name|path" of each place of a group, empty when the group is missing
    std::vector<std::string> placesOf(const std::string& aGroupName) {
        std::vector<std::string> res;
        auto* groupPtr = getPlacesGroupPtr(aGroupName);
        if (groupPtr != nullptr) {
            for (const auto& place : groupPtr->places) {
                res.push_back(place.name + "|" + place.path);
            }
        }
        return res;
    }
};

}  // namespace

#pragma endregion

#pragma region Group

// a group registered again keeps its places, its settings are updated
bool Test_IGFD_Places_Group_0() {
    TestPlaces places;
    if (!places.addPlacesGroup("bookmarks", 0U, true, false)) return false;
    places.getPlacesGroupPtr("bookmarks")->addPlace("docs", "/home/docs", true);
    if (!places.addPlacesGroup("bookmarks", 3U, false, true)) return false;  // what openDialog does at each opening
    if (places.placesOf("bookmarks") != std::vector<std::string>({"docs|/home/docs"})) return false;
    const auto* groupPtr = places.getPlacesGroupPtr("bookmarks");
    if ((groupPtr->displayOrder != 3U) || groupPtr->canBeEdited || !groupPtr->defaultOpened) return false;
    if (!groupPtr->canBeSaved) return false;  // it still holds a place to save
    if (places.orderedNames() != std::vector<std::string>({"bookmarks"})) return false;  // listed once
    if (places.addPlacesGroup("", 0U)) return false;
    return true;
}

// the groups are listed by display order, the registration order is kept for equal orders, a removed group leaves the list
bool Test_IGFD_Places_Order_0() {
    TestPlaces places;
    places.addPlacesGroup("a", 5U);
    places.addPlacesGroup("b", 1U);
    places.addPlacesGroup("c", 5U);
    places.addPlacesGroup("d", 0U);
    if (places.orderedNames() != std::vector<std::string>({"d", "b", "a", "c"})) return false;
    places.addPlacesGroup("a", 0U);  // moved, after the group already at 0
    if (places.orderedNames() != std::vector<std::string>({"d", "a", "b", "c"})) return false;
    if (!places.removePlacesGroup("b")) return false;
    if (places.removePlacesGroup("b")) return false;
    if (places.orderedNames() != std::vector<std::string>({"d", "a", "c"})) return false;
    if (places.getPlacesGroupPtr("b") != nullptr) return false;
    return true;
}

#pragma endregion

#pragma region Place

// a place is its name and its path : the same one again is updated, not duplicated
bool Test_IGFD_Places_Duplicate_0() {
    TestPlaces places;
    places.addPlacesGroup("bookmarks", 0U, true);
    auto* groupPtr = places.getPlacesGroupPtr("bookmarks");
    if (!groupPtr->addPlace("src", "/a/src", true)) return false;
    if (!groupPtr->addPlace("src", "/a/src", true)) return false;  // the + button twice in the same folder
    if (!groupPtr->addPlace("src", "/b/src", true)) return false;  // another folder of the same name
    if (!groupPtr->addPlace("other", "/a/src", true)) return false;
    if (places.placesOf("bookmarks") != std::vector<std::string>({"src|/a/src", "src|/b/src", "other|/a/src"})) return false;
    if (groupPtr->addPlace("", "/a", true) || groupPtr->addPlace("a", "", true)) return false;
    return true;
}

// a rename is refused when empty or when another place of the same path wears the name
bool Test_IGFD_Places_Rename_0() {
    TestPlaces places;
    places.addPlacesGroup("bookmarks", 0U, true);
    auto* groupPtr = places.getPlacesGroupPtr("bookmarks");
    groupPtr->addPlace("first", "/a", true);
    groupPtr->addPlace("second", "/a", true);
    groupPtr->addPlace("third", "/b", true);
    groupPtr->addPlaceSeparator();
    if (groupPtr->renamePlace(1U, "")) return false;
    if (groupPtr->renamePlace(1U, "first")) return false;  // "first" on /a already
    if (!groupPtr->renamePlace(2U, "first")) return false;  // "first" on /b is another place
    if (!groupPtr->renamePlace(1U, "second")) return false;  // its own name : nothing changes
    if (groupPtr->renamePlace(3U, "separator")) return false;
    if (groupPtr->renamePlace(4U, "outside")) return false;
    if (places.placesOf("bookmarks") != std::vector<std::string>({"first|/a", "second|/a", "first|/b", "|"})) return false;
    return true;
}

#pragma endregion

#pragma region Serialization

// the saved places come back the same, several groups, without the code places nor the not editable groups
bool Test_IGFD_Places_Serialize_0() {
    TestPlaces saved;
    saved.addPlacesGroup("code", 0U, false);
    saved.getPlacesGroupPtr("code")->addPlace("root", "/", false);
    saved.addPlacesGroup("first", 1U, true);
    saved.getPlacesGroupPtr("first")->addPlace("a", "/a", true);
    saved.getPlacesGroupPtr("first")->addPlace("b", "/b", true);
    saved.getPlacesGroupPtr("first")->addPlace("byCode", "/c", false);
    saved.addPlacesGroup("empty", 2U, true);
    saved.addPlacesGroup("second", 3U, true);
    saved.getPlacesGroupPtr("second")->addPlace("d", "/d", true);
    const auto buffer = saved.serializePlaces();
    TestPlaces loaded;
    loaded.deserializePlaces(buffer);
    if (loaded.orderedNames() != std::vector<std::string>({"first", "second"})) return false;
    if (loaded.placesOf("first") != std::vector<std::string>({"a|/a", "b|/b"})) return false;
    if (loaded.placesOf("second") != std::vector<std::string>({"d|/d"})) return false;
    // read again : nothing doubled, and written again the same
    loaded.deserializePlaces(buffer);
    if (loaded.placesOf("first") != std::vector<std::string>({"a|/a", "b|/b"})) return false;
    if (loaded.serializePlaces() != buffer) return false;
    // the format of the files already saved is still read
    TestPlaces old;
    old.deserializePlaces("###bookmarks###n1##p1##n2##p2");
    if (old.placesOf("bookmarks") != std::vector<std::string>({"n1|p1", "n2|p2"})) return false;
    return true;
}

// the places read before the app registers their group (before the first opening) stay after the registration
bool Test_IGFD_Places_Serialize_1() {
    TestPlaces places;
    places.deserializePlaces("###bookmarks###docs##/home/docs");
    places.addPlacesGroup("bookmarks", 0U, true, false);  // the registration of openDialog
    if (places.placesOf("bookmarks") != std::vector<std::string>({"docs|/home/docs"})) return false;
    places.getPlacesGroupPtr("bookmarks")->addPlace("music", "/home/music", true);
    places.addPlacesGroup("bookmarks", 0U, true, false);  // the next opening
    if (places.placesOf("bookmarks") != std::vector<std::string>({"docs|/home/docs", "music|/home/music"})) return false;
    return true;
}

// a malformed buffer is read as far as it makes sense, never out of bounds
bool Test_IGFD_Places_Serialize_2() {
    const char* const buffers[] = {"", "##", "######", "###a###", "###a###n", "###a###n##p###b", "#####a##p###"};
    for (const auto* buffer : buffers) {
        TestPlaces places;
        places.deserializePlaces(buffer);
        for (const auto& name : places.orderedNames()) {
            for (const auto& place : places.placesOf(name)) {
                if ((place.front() == '|') || (place.back() == '|')) return false;  // never a place without name or path
            }
        }
    }
    TestPlaces places;
    places.deserializePlaces("###a###n##p###b");
    if (places.placesOf("a") != std::vector<std::string>({"n|p"})) return false;
    if (places.getPlacesGroupPtr("b") != nullptr) return false;  // a name without places
    return true;
}

#pragma endregion

#endif  // USE_PLACES_FEATURE

#pragma region Entry Point

#define IfTestExist(testName) \
    if (aTest == std::string(#testName)) return testName()

bool Test_Places(const std::string& aTest) {
#ifdef USE_PLACES_FEATURE
    IfTestExist(Test_IGFD_Places_Group_0);
    else IfTestExist(Test_IGFD_Places_Order_0);
    else IfTestExist(Test_IGFD_Places_Duplicate_0);
    else IfTestExist(Test_IGFD_Places_Rename_0);
    else IfTestExist(Test_IGFD_Places_Serialize_0);
    else IfTestExist(Test_IGFD_Places_Serialize_1);
    else IfTestExist(Test_IGFD_Places_Serialize_2);
#endif  // USE_PLACES_FEATURE

    assert(0);

    return false;
}

#pragma endregion
