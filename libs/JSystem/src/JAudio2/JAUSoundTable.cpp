//
// JAUSoundTable
//

#include "JSystem/JSystem.h" // IWYU pragma: keep

#include "JSystem/JAudio2/JAUSoundTable.h"

void JAUSoundTable::init(void const* param_0) {
    if (param_0 != NULL) {
        field_0x0.init(param_0);
    } else {
        field_0x0.reset();
    }
}

u8 JAUSoundTable::getTypeID(JAISoundID param_0) const {
    if (param_0.isAnonymous()) {
        return 0xff;
    }
    JAUSoundTableSection* section = field_0x0.getSection(param_0.id_.info.type.parts.sectionID);
    if (section == NULL) {
        return 0xff;
    }
    JAUSoundTableGroup* group = field_0x0.getGroup(section, param_0.id_.info.type.parts.groupID);
    if (group == NULL) {
        return 0xff;
    }
    return group->getTypeID(param_0.id_.info.waveID);
}

JAUSoundTableItem* JAUSoundTable::getData(JAISoundID param_0) const {
    if (param_0.isAnonymous()) {
        return NULL;
    }
    JAUSoundTableSection* section = field_0x0.getSection(param_0.id_.info.type.parts.sectionID);
    if (section == NULL) {
        return NULL;
    }
    JAUSoundTableGroup* group = field_0x0.getGroup(section, param_0.id_.info.type.parts.groupID);
    if (group == NULL) {
        return NULL;
    }
    return getItem(group, param_0.id_.info.waveID);
}

int JAUSoundTable::getNumGroups_inSection(u8 sectionID) const {
    JAUSoundTableSection* section = field_0x0.getSection(sectionID);
    if (section == NULL) {
        return 0;
    }
    return section->mNumGroups;
}

int JAUSoundTable::getNumItems_inGroup(u8 sectionID, u8 groupID) const {
    JAUSoundTableSection* section = field_0x0.getSection(sectionID);
    if (section == NULL) {
        return 0;
    }
    JAUSoundTableGroup* group = field_0x0.getGroup(section, groupID);
    if (group == NULL) {
        return 0;
    }
    return group->mNumItems;
}

void JAUSoundNameTable::init(void const* param_0) {
    if (param_0 != NULL) {
        field_0x0.init(param_0);
    } else {
        field_0x0.reset();
    }
}

int JAUSoundNameTable::getNumGroups_inSection(u8) const {
    return 0;
}

int JAUSoundNameTable::getNumItems_inGroup(u8, u8) const {
    return 0;
}

const char* JAUSoundNameTable::getName(JAISoundID) const {
    return "";
}

const char* JAUSoundNameTable::getGroupName(JAISoundID) const {
    return "";
}
