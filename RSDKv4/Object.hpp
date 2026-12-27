#ifndef OBJECT_H
#define OBJECT_H

#define NATIVEENTITY_COUNT (0x100)

#if RETRO_VANILLA_LIKE
#define ENTITY_COUNT     (0x4A0)
#else
#define ENTITY_COUNT     (0x1000)
#endif
#define TEMPENTITY_START (ENTITY_COUNT - 0x80)
#define OBJECT_COUNT     (0x100)
#define TYPEGROUP_COUNT  (0x103)

enum ObjectControlModes {
    CONTROLMODE_NONE   = -1,
    CONTROLMODE_NORMAL = 0,
};

struct TypeGroupList {
    int entityRefs[ENTITY_COUNT];
    int listSize;
};

// If adding more entries to the Entity struct
// Make sure it fits the PACKET_SIZE defined in Networking.hpp, and DATASIZE defined in Server/Server.py, minus 16
// If it doesnt, you can simply make the numbers larger (but they MUST match)

// As of writing, the entity struct is
// int((16+64)*8) + ushort((1)*2) + byte(26+5) + char(16*256) = 0x12A1 bytes large
// Which, as of writing, fits into the current size of PACKET_SIZE/DATASIZE (0x1300 - 16)
// I fear making this number larger will increase latency, so try to not bump the number up more than necessary
// - Kotas
struct Entity {
    int xpos;
    int ypos;
    int xvel;
    int yvel;
    int speed;
    int values[64];
    int state;
    int angle;
    int scale;
    int xscale;
    int yscale;
    int rotation;
    int alpha;
    int animationTimer;
    int animationSpeed;
    int lookPosX;
    int lookPosY;
    ushort groupID;
    byte type;
    byte propertyValue;
    byte priority;
    byte drawOrder;
    byte direction;
    byte inkEffect;
    byte animation;
    byte prevAnimation;
    byte frame;
    byte collisionMode;
    byte collisionPlane;
    sbyte controlMode;
    byte controlLock;
    byte pushing;
    byte visible;
    byte tileCollisions;
    byte objectInteractions;
    byte gravity;
    byte left;
    byte right;
    byte up;
    byte down;
    byte jumpPress;
    byte jumpHold;
    byte keyFlip;
    byte scrollTracking;
    // was 3 on S1 release, but bumped up to 5 for S2
    byte floorSensors[RETRO_REV00 ? 3 : 5];
    char stringValue[16][256];
};

struct NativeEntityBase {
    void (*eventCreate)(void *objPtr);
    void (*eventMain)(void *objPtr);
    int slotID;
    int objectID;
};

struct NativeEntity {
    void (*eventCreate)(void *objPtr);
    void (*eventMain)(void *objPtr);
    int slotID;
    int objectID;
    void *extra[0x100];
};

enum ObjectTypes {
    OBJ_TYPE_BLANKOBJECT = 0 // 0 is always blank obj
};

enum ObjectGroups {
    GROUP_ALL = 0 // 0 is always "all"
};

enum ObjectPriority {
    // The entity is active if the entity is on screen or within 128 pixels of the screen borders on any axis
    PRIORITY_BOUNDS,
    // The entity is always active, unless the stage state is PAUSED/FROZEN
    PRIORITY_ACTIVE,
    // Same as PRIORITY_ACTIVE, the entity even runs when the stage state is PAUSED/FROZEN
    PRIORITY_ALWAYS,
    // Same as PRIORITY_BOUNDS, however it only does checks on the x-axis, so when in bounds on the x-axis, the y position doesn't matter
    PRIORITY_XBOUNDS,
    // Same as PRIORITY_XBOUNDS, however the entity's type will be set to BLANK OBJECT when it becomes inactive
    PRIORITY_XBOUNDS_DESTROY,
    // Never Active.
    PRIORITY_INACTIVE,
    // Same as PRIORITY_BOUNDS, but uses the smaller bounds (32px off screen rather than the normal 128)
    PRIORITY_BOUNDS_SMALL,
    // Same as PRIORITY_ACTIVE, but uses the smaller bounds in object.outOfBounds
    PRIORITY_ACTIVE_SMALL
};

// Native Objects
extern int nativeEntityPos;

extern int activeEntityList[NATIVEENTITY_COUNT];
extern byte objectRemoveFlag[NATIVEENTITY_COUNT];
extern NativeEntity objectEntityBank[NATIVEENTITY_COUNT];
extern int nativeEntityCount;

extern int nativeEntityCountBackup;
extern int backupEntityList[NATIVEENTITY_COUNT];
extern NativeEntity objectEntityBackup[NATIVEENTITY_COUNT];

extern int nativeEntityCountBackupS;
extern int backupEntityListS[NATIVEENTITY_COUNT];
extern NativeEntity objectEntityBackupS[NATIVEENTITY_COUNT];

// Game Objects
extern int objectEntityPos;
extern int curObjectType;
extern Entity objectEntityList[ENTITY_COUNT * 2];
extern int processObjectFlag[ENTITY_COUNT];
extern TypeGroupList objectTypeGroupList[TYPEGROUP_COUNT];

extern char typeNames[OBJECT_COUNT][0x40];

extern int OBJECT_BORDER_X1;
extern int OBJECT_BORDER_X2;
extern int OBJECT_BORDER_X3;
extern int OBJECT_BORDER_X4;
extern const int OBJECT_BORDER_Y1;
extern const int OBJECT_BORDER_Y2;
extern const int OBJECT_BORDER_Y3;
extern const int OBJECT_BORDER_Y4;

void ProcessStartupObjects();
void ProcessObjects();
void ProcessPausedObjects();
void ProcessFrozenObjects();
void Process2PObjects();
void ProcessSplitscreenObjects();

void SetObjectTypeName(const char *objectName, int objectID);

extern int playerListPos;

void ProcessObjectControl(Entity *entity);

void InitNativeObjectSystem();
NativeEntity *CreateNativeObject(void (*objCreate)(void *objPtr), void (*objMain)(void *objPtr));
void RemoveNativeObject(NativeEntityBase *NativeEntry);
void ResetNativeObject(NativeEntityBase *obj, void (*objCreate)(void *objPtr), void (*objMain)(void *objPtr));
void ProcessNativeObjects();
inline void BackupNativeObjects()
{
    memcpy(backupEntityList, activeEntityList, sizeof(activeEntityList));
    memcpy(objectEntityBackup, objectEntityBank, sizeof(objectEntityBank));
    nativeEntityCountBackup = nativeEntityCount;
}
inline void BackupNativeObjectsSettings()
{
    memcpy(backupEntityListS, activeEntityList, sizeof(activeEntityList));
    memcpy(objectEntityBackupS, objectEntityBank, sizeof(objectEntityBank));
    nativeEntityCountBackupS = nativeEntityCount;
}
void RestoreNativeObjects();
void RestoreNativeObjectsNoFade();
void RestoreNativeObjectsSettings();
inline NativeEntity *GetNativeObject(uint objID)
{
    if (objID >= NATIVEENTITY_COUNT)
        return nullptr;
    else
        return &objectEntityBank[objID];
}

// Custom, used for cleaning purposes
inline void RemoveNativeObjectType(void (*eventCreate)(void *objPtr), void (*eventMain)(void *objPtr))
{
    for (int i = nativeEntityCount - 1; i >= 0; --i) {
        NativeEntity *entity = &objectEntityBank[activeEntityList[i]];
        if (entity->eventCreate == eventCreate && entity->eventMain == eventMain) {
            RemoveNativeObject((NativeEntityBase *)entity);
        }
    }
}
inline void ClearNativeObjects()
{
    nativeEntityCount = 0;
    memset(objectEntityBank, 0, sizeof(objectEntityBank));
}

#endif // !OBJECT_H
