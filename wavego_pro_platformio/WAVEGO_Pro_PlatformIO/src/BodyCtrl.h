#ifndef BODY_CTRL_H
#define BODY_CTRL_H

#include <SCServo.h>
#include "GaitEngine.h"

class BodyCtrl{
private:
    SCSCL sc;
    int ServoMiddlePWM[12]; // array to store the zero position of each joint
    int jointsCurrentPos[12]; // array to store the current position of each joint (feedback)
    int legPosBuffer[12] = { 16, 95, 25,
                            -16, 95, 25,
                             16, 95, 25,
                            -16, 95, 25}; // arry to store the position of every leg
    u16 GoalPWM[12]; // array to store the goal position of each joint
    double GoalAngle[12]; // array to store the goal angle of each joint
    u16 speedArray[12] = { 0, 0, 0,
                           0, 0, 0,
                           0, 0, 0,
                           0, 0, 0}; // array to store the speed of each joint
    // int directionArray[12]; // array to store the direction of each joint
    int ServoDirection[16] = { 1, -1, -1,
                               1,  1, -1,
                              -1,  1,  1,
                              -1, -1,  1};
    // int jointID[12] = {52, 53, 51, 42, 43, 41, 22, 23, 21, 32, 33, 31};
    u8 jointID[12] = {53, 52, 51, 41, 42, 43, 23, 22, 21, 31, 32, 33};
    double linkageBuffer[32] = {0, 0, 0, 0, 0, 0, 0, 0,
                                0, 0, 0, 0, 0, 0, 0, 0,
                                0, 0, 0, 0, 0, 0, 0, 0,
                                0, 0, 0, 0, 0, 0, 0, 0};
    gait::Engine engine_;
    bool engineDonePending_ = false;
    // Assembly/debug mode (jumper GPIO12 -> 3V3). Was a file-scope global in
    // BodyCtrl.cpp that nothing ever assigned, so both guards built on it
    // (`!debugMode && !funcMode` / `debugMode || funcMode`) were dead code.
    bool debugMode_ = false;

public:
    BodyCtrl() {
        // Initialize jointsZeroPos array
        for(int i = 0; i < 12; i++) {
            ServoMiddlePWM[i] = 511; // or any other default value
            jointsCurrentPos[i] = 511; // or any other default value
            GoalPWM[i] = 511; // or any other default value
        }
        // directionArray[0] = -1;
        // directionArray[1] = 1; 
        // directionArray[2] = -1;
        // directionArray[3] = 1;
        // directionArray[4] = -1;
        // directionArray[5] = 1;
        // directionArray[6] = 1;
        // directionArray[7] = -1;
        // directionArray[8] = 1;
        // directionArray[9] = -1;
        // directionArray[10] = 1;
        // directionArray[11] = -1;
    }
    void init();
    void jointMiddle();
    void releaseTorque();
    void singleServoCtrl(int id, int pos, int noidea, int speed);
    int* getJointsZeroPosArray();
    void setJointsZeroPosArray(int values[]);
    int* getServoFeedback();
    void setCurrentPosZero();

    void jointAngle(int joint, double angleW);
    void allJointAngle(double angleWs[]);
    void allJointAngle();
    void updateGoalAngle(double angleWs[]);
    double mapDouble(double x, double in_min, double in_max, double out_min, double out_max);
    void jointRad(int joint, double rad);
    void moveTrigger();
    void stand();

    void simpleLinkageIK(double LA, double LB, double aIn, double bIn, uint8_t outputAlpha, uint8_t outputBeta, uint8_t outputDelta);
    void wigglePlaneIK(double LA, double aIn, double bIn, uint8_t outputAlpha, uint8_t outputLen);
    void singleLegPlaneIK(double LS, double LA, double LC, double LD, double LE, double xIn, double yIn, uint8_t outputBeta, uint8_t outputX, uint8_t outputY);
    void singleLegCtrl(uint8_t LegNum, double xPos, double yPos, double zPos);
    void standUp();
    void standUp(double cmdInput);
    void singleGaitCtrl(uint8_t LegNum, uint8_t statusInput, float cycleInput, float directionInput, double extendedX, double extendedZ);
    void simpleGait(float GlobalInput, float directionAngle, int turnCmd);
    void triangularGait(float GlobalInput, float directionAngle, int turnCmd);
    void gaitTypeCtrl(float GlobalStepInput, float directionCmd, int turnCmd);
    void standMassCenter(float aInput, float bInput);
    void pitchYawRollHeightCtrl(float pitchInput, float yawInput, float rollInput, float heightInput);
    void balancing(float ACC_Y, float ACC_X);
    void massCenerAdjustTestLoop();

    void inputCmd(int fb, int lr);
    void setInterpolationParams(int delayInput, float iterateInput);
    void setGaitParams(double maxHeight, double minHeight, double height, double lift,
            double range, double acc, double extendedX, double extendedZ, double sideMax, double massAdjust);
    void robotCtrl();

    // ---- parametric gait engine (T:117) ----
    // Applies live-variable bounds (WALK_HEIGHT_MIN/MAX/ACC/LIFT), anchors
    // height easing to the live WALK_HEIGHT, and zeroes the legacy FB/LR
    // vector so the two locomotion paths never fight.
    void configureEngine(const gait::Params& p);
    bool engineActive() { return engine_.active(); }
    // Assembly mode. While on, the gait/balance/engine paths stand down so
    // raw servo calibration (T:102/103) is not fought by robotCtrl(). Set by
    // wireDebugDetect() in main.cpp on the rising edge of the GPIO12 jumper.
    void setDebugMode(bool on) { debugMode_ = on; }
    bool debugActive() const { return debugMode_; }
    gait::Engine& engine() { return engine_; }
    // One engine tick: writes engine cadence/geometry into the live WALK_*
    // variables and drives the existing gaitTypeCtrl IK path.
    void engineCtrl();
    // Poll the one-shot distance-complete event (T:-117 feedback).
    bool checkEngineDone(float& traveledMm, uint32_t& cycles);
    
    float linearCtrl(float numStart, float numEnd, float rateInput);
    float besselCtrl(float numStart, float numEnd, float rateInput);
    void functionStayLow();
    void functionHandshake();
    void functionJump();
    
    void pitchYawRoll(float pitchInput, float yawInput, float rollInput);
    void steadyCtrl(int cmd);

    void ugvCtrl(float leftSpd, float rightSpd);
    void ptCtrl(float axisX, float axisY);
};

#endif // BODYCTRL_H