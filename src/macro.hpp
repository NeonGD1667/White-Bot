#pragma once

// Old GDR1 replay model (namespace wbleg) that Macro still derives from, plus the global WhiteBotVersion.
#include "replay/legacy/legacy_gdr.hpp"
// Unified replay library: GDR1 / GDR2 / WBR codecs (namespace gdr).
#include "replay/gdr.hpp"
#include "replay/gdr_wb_adapter.hpp"

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#define SLC_NO_DEFAULT
#include "replay/slc/slc.hpp"

using namespace geode::prelude;

#define DIF(a, b) (std::fabs((a) - (b)) > 0.001f)

const std::vector<float> safeValues = {
    1.0f / 240, 1.0f / 120, 1.0f / 80,  1.0f / 60,  1.0f / 48,
    1.0f / 40,  1.0f / 30,  1.0f / 24,  1.0f / 20,  1.0f / 16,
    1.0f / 15, 1.0f / 12, 1.0f / 10, 1.0f / 8,   1.0f / 6,
    1.0f / 5,  1.0f / 4,   1.0f / 3,   1.0f / 2
};

enum state {
    none,
    recording,
    playing
};

struct input : wbleg::Input {
    input() = default;

    input(
        int frame,
        int button,
        bool player2,
        bool down
    )
        : Input(frame, button, player2, down) {}

    bool operator==(input const& other) const {
        return frame == other.frame &&
               player2 == other.player2 &&
               button == other.button &&
               down == other.down;
    }
};

// True when this bot recorded the macro, so playback must count frames the same
// way recording did. Saved files are labelled "White Bot" / "v4".
inline bool isNativeMacro(std::string const& bot, std::string const& version) {
    return bot == "Dll Bot" || (bot == "White Bot" && version == "v4");
}

struct Macro : wbleg::Replay<Macro, input> {
    Macro() : Replay("White Bot", WhiteBotVersion.c_str()) {}

    bool canChangeFPS = true;
    uintptr_t seed = 0;
    bool DllBotMacro = true;
    bool platformer = false;

    static void recordAction(
        int frame,
        int button,
        bool player2,
        bool hold
    );

    static void recordFrameFix(
        int frame,
        PlayerObject* p1,
        PlayerObject* p2
    );

    // Serialization entry points. These HIDE the same-named members of wbleg::Replay (same signatures, same
    // call sites) and are implemented on top of the unified gdr:: library, so they accept GDR1 (MessagePack /
    // JSON), GDR2 and WBR data and detect the format from the content.
    // On failure importData returns a default Macro, exactly like the old implementation; use tryImport() to get
    // the reason.
    static Macro importData(
        std::vector<std::uint8_t> const& data,
        bool importInputs = true
    );

    static std::optional<Macro> tryImport(
        std::vector<std::uint8_t> const& data,
        std::string* error = nullptr,
        bool importInputs = true
    );

    // Result of Macro::readFile().
    struct LoadResult {
        bool ok = false;
        // Id shown in the UI alert: 44 = SLC, 45 = XD, 48 = GDR2, 49 = GDR1 / WBR / unknown content,
        // 50 = the file could not be read.
        int errorId = 0;
        std::string message; // human-readable reason, empty on success
    };

    // Reads ANY supported macro file into `out` without modifying Global::get().macro:
    //   .xd, .slc2, .slc3  -> by extension (their loaders install into Global, which is restored afterwards)
    //   everything else    -> detected from the content: GDR1 (MessagePack / JSON), GDR2, WBR
    // This is the single loading path used by the macro list, the import button and merge.
    static LoadResult readFile(
        asp::fs::Path const& path,
        Macro& out
    );

    // Result of Macro::importToFolder().
    struct ImportResult {
        bool ok = false;
        // 44 SLC / 45 XD / 48 GDR2 / 49 GDR1-WBR-unknown / 50 unreadable (same as LoadResult), 47 the destination
        // file could not be written, 51 the macro could not be converted.
        int errorId = 0;
        std::string message;
        asp::fs::Path createdPath;
        bool fromXd = false; // the UI shows the ".xd may not work" warning
    };

    // Imports a macro file into the macros folder. The file is validated first (nothing is written for a bad file).
    //   GDR2, WBR (detected from the content) and SLC2 / SLC3 are stored byte for byte, nothing is converted;
    //   GDR1 (MessagePack / JSON) and XD are stored as readable .gdr.json, as before.
    // An existing file is never overwritten: "name (1).ext", "name (2).ext"...
    static ImportResult importToFolder(
        asp::fs::Path const& source,
        asp::fs::Path const& folder
    );

    // json == true -> GDR1 JSON text, false -> GDR1 MessagePack. Returns an empty vector on failure.
    std::vector<std::uint8_t> exportData(
        bool exportJson = false
    );

    // Legacy GDR
    static int save(
        std::string author,
        std::string desc,
        std::string path,
        bool json = false
    );

    // XD format
    static int saveXD(
        std::string author,
        std::string desc,
        std::string path
    );

    static bool loadXDFile(
        asp::fs::Path path
    );

    static Macro XDtoGDR(
        asp::fs::Path path
    );

    // GDR2
    static int saveGDR2(
        std::string author,
        std::string desc,
        std::string path
    );

    static bool isGDR2Data(
        std::vector<std::uint8_t> const& data
    );

    static std::optional<Macro> importGDR2(
        std::vector<std::uint8_t> const& data
    );

    std::vector<std::uint8_t> exportGDR2();

    // WBR (new White Bot replay format, see replay/gdr.hpp)
    static int saveWBR(
        std::string author,
        std::string desc,
        std::string path
    );

    // Hydro (.hydro) — preferred for long macros (≈4+ minutes)
    static int saveHydro(
        std::string author,
        std::string desc,
        std::string path
    );

    static int saveOxy(
        std::string author,
        std::string desc,
        std::string path
    );

    std::vector<std::uint8_t> exportWBR();

    // SLC2
    static int saveSLC2(
        std::string author,
        std::string desc,
        std::string path
    );

    static bool loadSLC2(
        asp::fs::Path path
    );

    // SLC3
    static int saveSLC3(
        std::string author,
        std::string desc,
        std::string path
    );

    static bool loadSLC3(
        asp::fs::Path path
    );

    static void autoSave(
        GJGameLevel* level,
        int number
    );

    static void tryAutosave(
        GJGameLevel* level,
        CheckpointObject* cp
    );

    static void updateInfo(
        PlayLayer* pl
    );

    static void updateTPS();

    static void resetVariables();

    static void resetState(
        bool cp = false
    );

    static void togglePlaying();

    static void toggleRecording();

    static bool shouldStep();

    static bool flipControls();
};

struct button {
    int button;
    bool player2;
    bool down;
};

struct PlayerData {
#ifdef GEODE_IS_WINDOWS
    std::unordered_map<int, GJPointDouble> m_rotateObjectsRelated;
    std::unordered_map<int, GameObject*> m_maybeRotatedObjectsMap;
    std::unordered_set<int> m_touchedRings;
    std::unordered_set<int> m_ringRelatedSet;
    std::map<int, bool> m_jumpPadRelated;
    std::map<int, bool> m_holdingButtons;
#endif

    std::vector<float> m_playerFollowFloats;
    cocos2d::CCPoint position;
    float rotation;
    bool m_holdingRight;
    bool m_holdingLeft;
    cocos2d::CCNode* m_mainLayer;
    bool m_wasTeleported;
    bool m_fixGravityBug;
    bool m_reverseSync;
    double m_yVelocityBeforeSlope;
    double m_dashX;
    double m_dashY;
    double m_dashAngle;
    double m_dashStartTime;
    DashRingObject* m_dashRing;
    double m_slopeStartTime;
    bool m_justPlacedStreak;
    GameObject* m_maybeLastGroundObject;
    cocos2d::CCDictionary* m_collisionLogTop;
    cocos2d::CCDictionary* m_collisionLogBottom;
    cocos2d::CCDictionary* m_collisionLogLeft;
    cocos2d::CCDictionary* m_collisionLogRight;
    int m_lastCollisionBottom;
    int m_lastCollisionTop;
    int m_lastCollisionLeft;
    int m_lastCollisionRight;
    int m_unk50C;
    int m_unk510;
    GameObject* m_currentSlope2;
    GameObject* m_preLastGroundObject;
    float m_slopeAngle;
    bool m_slopeSlidingMaybeRotated;
    bool m_quickCheckpointMode;
    GameObject* m_collidedObject;
    GameObject* m_lastGroundObject;
    GameObject* m_collidingWithLeft;
    GameObject* m_collidingWithRight;
    int m_maybeSavedPlayerFrame;
    double m_scaleXRelated2;
    double m_groundYVelocity;
    double m_yVelocityRelated;
    double m_scaleXRelated3;
    double m_scaleXRelated4;
    double m_scaleXRelated5;
    bool m_isCollidingWithSlope;
    bool m_isBallRotating;
    bool m_unk669;
    GameObject* m_currentSlope3;
    GameObject* m_currentSlope;
    double unk_584;
    int m_collidingWithSlopeId;
    bool m_slopeFlipGravityRelated;
    cocos2d::CCArray* m_particleSystems;
    float m_slopeAngleRadians;
    float m_rotationSpeed;
    float m_rotateSpeed;
    bool m_isRotating;
    bool m_isBallRotating2;
    bool m_hasGlow;
    bool m_isHidden;
    double m_speedMultiplier;
    double m_yStart;
    double m_gravity;
    float m_trailingParticleLife;
    float m_unk648;
    double m_gameModeChangedTime;
    bool m_padRingRelated;
    bool m_maybeReducedEffects;
    bool m_maybeIsFalling;
    bool m_shouldTryPlacingCheckpoint;
    bool m_playEffects;
    bool m_maybeCanRunIntoBlocks;
    bool m_hasGroundParticles;
    bool m_hasShipParticles;
    bool m_isOnGround3;
    bool m_checkpointTimeout;
    double m_lastCheckpointTime;
    double m_lastJumpTime;
    double m_lastFlipTime;
    double m_flashTime;
    float m_flashRelated;
    float m_flashRelated1;
    double m_lastSpiderFlipTime;
    bool m_unkBool5;
    bool m_maybeIsVehicleGlowing;
    bool m_gv0096;
    bool m_gv0100;
    double m_accelerationOrSpeed;
    double m_snapDistance;
    bool m_ringJumpRelated;
    GameObject* m_objectSnappedTo;
    CheckpointObject* m_pendingCheckpoint;
    int m_onFlyCheckpointTries;
    bool m_maybeSpriteRelated;
    bool m_useLandParticles0;
    float m_landParticlesAngle;
    float m_landParticleRelatedY;
    int m_playerStreak;
    double m_slopeRotation;
    double m_currentSlopeYVelocity;
    double m_unk3d0;
    double m_blackOrbRelated;
    bool m_unk3e0;
    bool m_unk3e1;
    bool m_isAccelerating;
    bool m_isCurrentSlopeTop;
    double m_collidedTopMinY;
    double m_collidedBottomMaxY;
    double m_collidedLeftMaxX;
    double m_collidedRightMinX;
    bool m_canPlaceCheckpoint;
    bool m_maybeIsColliding;
    bool m_jumpBuffered;
    bool m_stateRingJump;
    bool m_wasJumpBuffered;
    bool m_wasRobotJump;
    unsigned char m_stateJumpBuffered;
    bool m_stateRingJump2;
    bool m_touchedRing;
    bool m_touchedCustomRing;
    bool m_touchedGravityPortal;
    bool m_maybeTouchedBreakableBlock;
    geode::SeedValueRSV m_jumpRelatedAC2;
    bool m_touchedPad;
    double m_yVelocity;
    double m_fallSpeed;
    bool m_isOnSlope;
    bool m_wasOnSlope;
    float m_slopeVelocity;
    bool m_maybeUpsideDownSlope;
    bool m_isShip;
    bool m_isBird;
    bool m_isBall;
    bool m_isDart;
    bool m_isRobot;
    bool m_isSpider;
    bool m_isUpsideDown;
    bool m_isDead;
    bool m_isOnGround;
    bool m_isGoingLeft;
    bool m_isSideways;
    bool m_isSwing;
    int m_reverseRelated;
    double m_maybeReverseSpeed;
    double m_maybeReverseAcceleration;
    float m_xVelocityRelated2;
    bool m_isDashing;
    int m_dashFireFrame;
    int m_groundObjectMaterial;
    float m_vehicleSize;
    float m_playerSpeed;
    cocos2d::CCPoint m_shipRotation;
    cocos2d::CCPoint m_lastPortalPos;
    float m_unkUnused3;
    bool m_isOnGround2;
    double m_lastLandTime;
    float m_platformerVelocityRelated;
    bool m_maybeIsBoosted;
    double m_scaleXRelatedTime;
    bool m_decreaseBoostSlide;
    bool m_unkA29;
    bool m_isLocked;
    bool m_controlsDisabled;
    cocos2d::CCPoint m_lastGroundedPos;
    cocos2d::CCArray* m_touchingRings;
    GameObject* m_lastActivatedPortal;
    bool m_hasEverJumped;
    bool m_ringOrStreakRelated;
    cocos2d::CCPoint m_position;
    bool m_isSecondPlayer;
    bool m_unkA99;
    double m_totalTime;
    bool m_isBeingSpawnedByDualPortal;
    float m_unkAAC;
    float m_unkAngle1;
    float m_yVelocityRelated3;
    bool m_gamevar0060;
    bool m_swapColors;
    bool m_gamevar0062;
    int m_followRelated;
    float m_unk838;
    int m_stateOnGround;
    // 2.2091: m_stateUnk became the (unused) float m_unusedFloatA80; the old
    // m_stateNoStickX / m_stateNoStickY / m_stateUnk2 bytes no longer exist.
    float m_stateUnk;
    int m_stateBoostX;
    int m_stateBoostY;
    int m_maybeStateForce2;
    int m_stateScale;
    double m_platformerXVelocity;
    bool m_leftPressedFirst;
    double m_scaleXRelated;
    bool m_maybeHasStopped;
    float m_xVelocityRelated;
    bool m_maybeGoingCorrectSlopeDirection;
    bool m_isSliding;
    double m_maybeSlopeForce;
    bool m_isOnIce;
    double m_physDeltaRelated;
    bool m_isOnGround4;
    int m_maybeSlidingTime;
    double m_maybeSlidingStartTime;
    double m_changedDirectionsTime;
    double m_slopeEndTime;
    bool m_isMoving;
    bool m_platformerMovingLeft;
    bool m_platformerMovingRight;
    bool m_isSlidingRight;
    double m_maybeChangedDirectionAngle;
    double m_unkUnused2;
    bool m_isPlatformer;
    int m_stateNoAutoJump;
    int m_stateDartSlide;
    int m_stateHitHead;
    int m_stateFlipGravity;
    float m_gravityMod;
    int m_stateForce;
    cocos2d::CCPoint m_stateForceVector;
    bool m_affectedByForces;
    float m_somethingPlayerSpeedTime;
    float m_playerSpeedAC;
    bool m_fixRobotJump;
    bool m_inputsLocked;
    bool m_gv0123;
    int m_iconRequestID;
    cocos2d::CCArray* m_unk958;
    int m_unkUnused;
    bool m_isOutOfBounds;
    float m_fallStartY;
    bool m_disablePlayerSqueeze;
    bool m_robotHasRun3;
    bool m_robotHasRun2;
    bool m_item20;
    bool m_ignoreDamage;
    bool m_enable22Changes;
};

struct CheckpointData {
    int frame;
    PlayerData p1;
    PlayerData p2;
    uintptr_t seed;
    int previousFrame;
};
