/*
 * -------------------------------------------------------------------
 * CircuitSetup.us Flux Capacitor
 * (C) 2023-2027 Thomas Winischhofer (A10001986)
 * https://github.com/realA10001986/Flux-Capacitor
 * https://fc.out-a-ti.me
 * This code was written without the use of artificial intelligence.
 *
 * Main controller
 *
 * -------------------------------------------------------------------
 * License: Modified MIT NON-AI
 * 
 * Permission is hereby granted, free of charge, to any person or entity
 * obtaining copy of this software and associated documentation files 
 * (the "Software"), to deal in the Software without restriction, including 
 * without limitation the rights to use, copy, modify, merge, publish, 
 * distribute, sublicense, and/or sell copies of the Software, and to 
 * permit persons to whom the Software is furnished to do so, subject to 
 * the following conditions:
 *
 * 1. The above copyright notice and this permission notice in its entirety 
 *    shall be included in all copies or substantial portions of the Software.
 *
 * 2. Links inside the Software pointing to the original source must not be
 *    changed or removed.
 *
 * 3. The Software and any modifications made to it may not be used for the
 *    purpose of training or improving machine learning algorithms, including
 *    but not limited to artificial intelligence, natural language processing, 
 *    or data mining. This condition applies to any derivatives, modifications, 
 *    or updates based on the Software code. Any usage of the Software in an 
 *    AI-training dataset is considered a breach of this License.
 *
 * 4. The Software may not be included in any dataset used for training or
 *    improving machine learning algorithms, including but not limited to 
 *    artificial intelligence, natural language processing, or data mining.
 *
 * 5. Any person or organization found to be in violation of these restrictions
 *    will be subject to legal action and may be held liable for any damages
 *    resulting from such use.
 * 
 * 6. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
 *    OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF 
 *    MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. 
 *    IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY 
 *    CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, 
 *    TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE 
 *    SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#include "fc_global.h"

#include <Arduino.h>
#include <WiFi.h>
#include "fcdisplay.h"
#include "input.h"

#include "fc_main.h"
#include "fc_config.h"
#include "fc_audio.h"
#include "fc_wifi.h"

unsigned long powerupMillis = 0;

// CenterLED PWM properties
#define CLED_FREQ     5000
#define CLED_CHANNEL  0
#define CLED_RES      8

// BoxLED PWM properties
#define BLED_FREQ     5000
#define BLED_CHANNEL  1
#define BLED_RES      8

// Speed pot
static bool useSKnob = false;
static unsigned long startSpdPot = 0;
#define SPD_SMOOTH_SIZE 4
static int rawSpd[SPD_SMOOTH_SIZE];
static int rawSpdIdx = 0;
static int anaReadCount = 0;
static long prev_avg, prev_raw, prev_raw2;
// Resolution for speed pot, 9-12 allowed
#define POT_RESOLUTION 9
#define POT_GRAN       45
static const uint16_t potSpeeds[POT_GRAN] = {
      3,   3,   3,   4,   5,   6,   7,   8,   9,  10,
     11,  12,  13,  14,  15,  16,  17,  18,  19,  20, 
     25,  30,  35,  40,  45,  50,  55,  60,  65,  70, 
     80,  90, 100, 110, 120, 140, 160, 180, 200, 250,
    300, 350, 400, 450, 500
};
static uint16_t ttramp[50] = { 0 };
static int ttrampidx = 0, ttrampsize = 0;

// The IR-remote object
static IRRemote ir_remote(0, IRREMOTE_PIN);
static uint8_t IRFeedBackPin = IR_FB_PIN;

// The center LED object
static PWMLED centerLED(LED_PWM_PIN);

// The Box LED object
static PWMLED boxLED(BLED_PWM_PIN);
static bool PLforBL = false;
uint16_t minBLL = 0;
const uint8_t mbllArray[5] = { 0, 1, 3, 8, 12 };

// The FC LEDs object
FCLEDs fcLEDs(1, SHIFT_CLK_PIN, REG_CLK_PIN, SERDATA_PIN, MRESET_PIN);

// The tt button / TCD tt trigger
static FCButton TTKey = FCButton(TT_IN_PIN,
    false,    // Button/Trigger is active HIGH
    false,    // Disable internal pull-up resistor
    true      // Enable internal pull-down resistor
);

#define TT_DEBOUNCE    50    // tt button debounce time in ms
#define TT_PRESS_TIME 200    // tt button will register a short press
#define TT_HOLD_TIME 5000    // time in ms holding the tt button will count as a long press
static bool isTTKeyPressed = false;
static bool isTTKeyHeld = false;

bool showUpdAvail = true;

bool networkTimeTravel = false;
bool networkReentry    = false;
bool networkAbort      = false;
bool networkAlarm      = false;
uint16_t networkLead   = ETTO_LEAD;
uint16_t networkP1     = 6600;

static bool tcdIsBusy  = false;
int         fcBusy     = 0;

int  networkUserSignal[2] = { 0, 0 };

static bool useTCDS     = false;
static bool usingTCDS   = false;
static bool spdIsGPS    = false;
static bool spdIsRoR    = false;
static int16_t tcdSpeed       = -1;
static int16_t oldTCDSpeed    = -2;
static unsigned long lastTCDSchange = 0;

static bool useNM = false;
static bool tcdNM = false;
bool        fluxNM = false;
static bool useFPO = false;
static bool tcdFPO = false;

static bool bttfnTT = true;
static bool k9refill = false;

bool doPrepareTT = false;
bool doWakeup = false;

static bool skipttblanim = false;

#define FLUXM2_SECS  30
#define FLUXM3_SECS  60
int                  playFLUX = DEF_PLAY_FLUX_SND;
static bool          fluxTimer = false;
static unsigned long fluxTimerNow = 0;
static unsigned long fluxTimeout = FLUXM2_SECS * 1000;

uint8_t              fluxPat = 0;

static bool          playTTsounds = true;

// Time travel status flags etc.
bool                 TTrunning = false;  // TT sequence is running
static bool          extTT = false;      // TT was triggered by TCD
static unsigned long TTstart = 0;
static unsigned long P0duration = ETTO_LEAD;
static unsigned long P1_maxtimeout = 10000;
static bool          TTP0 = false;
static bool          TTP1 = false;
static bool          TTP2 = false;
static unsigned long TTFInt = 0;
static unsigned long TTfUpdNow = 0;
static int           TTSSpd = 0;
static unsigned long TTbUpdNow = 0;
static unsigned long TTcUpdNow = 0;
static bool cDone = false, bDone = false, fDone = false;
static int           bP1idx = 0;
static const int16_t bP1Seq[] = { 
        0, 255,
       30, 0,
      120, 255,
      140, 0,
      200, 255,
      230, 0,
      380, 255,
      420, 0,
      510, 255,
      560, 0,
      650, 255,
      700, 0,
     1500, 0,
       -1, 0
};

// Durations of tt phases for internal tt
#define P0_DUR          5000    // acceleration phase
#define P1_DUR_TCD      6600    // time tunnel phase (synced; overruled by TCD network commands)
#define P1_DUR          5000    // time tunnel phase (stand-alone)
#define P2_DUR          3000    // re-entry phase (unused)

bool         TCDbyWire  = false;
static bool  noETTOLead = false;

static unsigned long volchgnow = 0;
static unsigned long spdchgnow = 0;
static unsigned long bllchgnow = 0;
static unsigned long ipachgnow = 0;
static unsigned long irlchgnow = 0;

static unsigned long ssLastActivity = 0;
static unsigned long ssDelay = 0;
static unsigned long ssOrigDelay = 0;
static bool          ssActive = false;

static bool          nmOld = false;
static bool          fpoOld = false;
bool                 FPBUnitIsOn = true;

static uint8_t       mprensigold = 0;

static bool          restoreToFact = false;

/*
 * Leave first column at 0 here, those will be filled
 * with learned keys.
 */
static uint32_t remote_codes[NUM_IR_KEYS][NUM_REM_TYPES] = {
//    L  Default     (L = Learned)
    { 0, 0x97483bfb },    // 0:  0
    { 0, 0xe318261b },    // 1:  1
    { 0, 0x00511dbb },    // 2:  2
    { 0, 0xee886d7f },    // 3:  3
    { 0, 0x52a3d41f },    // 4:  4
    { 0, 0xd7e84b1b },    // 5:  5
    { 0, 0x20fe4dbb },    // 6:  6
    { 0, 0xf076c13b },    // 7:  7
    { 0, 0xa3c8eddb },    // 8:  8
    { 0, 0xe5cfbd7f },    // 9:  9
    { 0, 0xc101e57b },    // 10: *
    { 0, 0xf0c41643 },    // 11: #
    { 0, 0x3d9ae3f7 },    // 12: arrow up
    { 0, 0x1bc0157b },    // 13: arrow down
    { 0, 0x8c22657b },    // 14: arrow left
    { 0, 0x0449e79f },    // 15: arrow right
    { 0, 0x488f3cbb }     // 16: OK/Enter
};

#define INPUTLEN_MAX 6
static char          inputBuffer[INPUTLEN_MAX + 8];
static char          inputBackup[INPUTLEN_MAX + 8];
static int           inputIndex = 0;
static bool          inputRecord = false;
static unsigned long lastKeyPressed = 0;
static int           maxIRctrls = NUM_REM_TYPES;

#define IR_FEEDBACK_DUR 300
static bool          irFeedBack = false;
static unsigned long irFeedBackNow = 0;
static unsigned long irFeedBackDur = IR_FEEDBACK_DUR;
static bool          irErrFeedBack = false;
static unsigned long irErrFeedBackNow = 0;
static int           irErrFBState = 0;
bool                 irShowPosFBDisplay = true;
bool                 irShowCmdFBDisplay = true;

bool                 irLocked = false;
static bool          noIR = false;      // for temporary disabling IR reception

bool                 IRLearning = false;
static uint32_t      backupIRcodes[NUM_IR_KEYS];
static int           IRLearnIndex = 0, IRLearnCount = 0;
static unsigned long IRLearnNow;
static bool          IRLwasActiveM;
static unsigned long IRFBLearnNow;
static bool          IRLearnBlink = false;
static bool          triggerIRLN = false;
static unsigned long triggerIRLNNow;
static int           irrCnt = 0;
#define IRRSEG 18

uint32_t             myRemID = 0x87654321;
static bool          remoteAllowed = false;
static bool          remMode = false;
static bool          remHoldKey = false;

uint16_t lastIRspeed = FC_SPD_IDLE;
uint16_t lastPotspeed = FC_SPD_IDLE;

static unsigned long pdsNow = 0;
static int16_t       pdsSeg[3] = { 0 };

// BTTF network
#define BTTFN_VERSION              1
#define BTTFN_SUP_MC            0x80
#define BTTFN_SUP_ND            0x40
#define BTTFN_SUP_DB            0x20
#define BTTF_PACKET_SIZE          48
#define BTTF_DEFAULT_LOCAL_PORT 1338
#define BTTFN_POLL_INT          1100
#define BTTFN_POLL_INT_FAST      800
#define BTTFN_RESPONSE_TO        700
#define BTTFN_KA_OFFSET            0
#define BTTFN_KA_INTERVAL  ((60+BTTFN_KA_OFFSET)*1000)
#define BTTFN_DATA_TO          15000
#define BTTFN_TYPE_ANY     0    // Any, unknown or no device
#define BTTFN_TYPE_FLUX    1    // Flux Capacitor
#define BTTFN_TYPE_SID     2    // SID
#define BTTFN_TYPE_PCG     3    // Dash Gauges
#define BTTFN_TYPE_VSR     4    // VSR
#define BTTFN_TYPE_AUX     5    // Aux (user custom device, Jukebox)
#define BTTFN_TYPE_REMOTE  6    // Futaba remote control
#define BTTFN_NOT_PREPARE  1
#define BTTFN_NOT_TT       2
#define BTTFN_NOT_REENTRY  3
#define BTTFN_NOT_ABORT_TT 4
#define BTTFN_NOT_ALARM    5
#define BTTFN_NOT_REFILL   6
#define BTTFN_NOT_FLUX_CMD 7
#define BTTFN_NOT_SID_CMD  8
#define BTTFN_NOT_PCG_CMD  9
#define BTTFN_NOT_WAKEUP   10
#define BTTFN_NOT_AUX_CMD  11
#define BTTFN_NOT_VSR_CMD  12
#define BTTFN_NOT_SPD      15
#define BTTFN_NOT_INFO     16
#define BTTFN_NOT_PDS      17
#define BTTFN_NOT_DATA     128  // bit only, not value
#define BTTFN_REMCMD_KP_PING     4
#define BTTFN_REMCMD_KP_KEY      5
#define BTTFN_REMCMD_KP_BYE      6
#define BTTFN_REM_MAX_COMMAND  BTTFN_REMCMD_KP_BYE
#define BTTFN_REMCMD_KEEPALIVE 101
#define BTTFN_REMCMD_DGREFILL  103
#define BTTFN_SSRC_NONE         0
#define BTTFN_SSRC_GPS          1
#define BTTFN_SSRC_ROTENC       2
#define BTTFN_SSRC_REM          3
#define BTTFN_SSRC_P0           4
#define BTTFN_SSRC_P1           5
#define BTTFN_SSRC_P2           6
#define BTTFN_TCDI1_NOREM     0x0001
#define BTTFN_TCDI1_NOREMKP   0x0002
#define BTTFN_TCDI1_EXT       0x0004
#define BTTFN_TCDI1_OFF       0x0008
#define BTTFN_TCDI1_NM        0x0010
#define BTTFN_TCDI2_BUSY      0x0001
#define BTTFN_TCDI2_TIMEINFO  0x8000
uint32_t             (*t)(uint8_t *, uint32_t, uint32_t);
static const uint8_t BTTFUDPHD[4] = { 'B', 'T', 'T', 'F' };
static bool          useBTTFN = false;
static WiFiUDP       bttfUDP;
static UDP*          fcUDP;
static WiFiUDP       bttfMcUDP;
static UDP*          fcMcUDP;
static byte          BTTFUDPBuf[BTTF_PACKET_SIZE];
static byte          BTTFUDPTBuf[BTTF_PACKET_SIZE];
static unsigned long BTTFNUpdateNow = 0;
static unsigned long bttfnFCPollInt = BTTFN_POLL_INT;
static unsigned long BTTFNTSRQAge = 0;
static unsigned long BTTFNLastCmdSent = 0;
static bool          BTTFNPacketDue = false;
static bool          BTTFNWiFiUp = false;
static uint8_t       BTTFNfailCount = 0;
static uint32_t      BTTFUDPID = 0;
static unsigned long lastBTTFNpacket = 0;
static unsigned long lastBTTFNKA = 0;
static unsigned long bttfnLastNotData = 0;
static unsigned long BTTFNstartPolling = 0;
static bool          BTTFNBootTO = false;
static bool          haveTCDIP = false;
static IPAddress     bttfnTcdIP;
static uint32_t      bttfnTCDSeqCnt = 0;
static uint32_t      bttfnTCDDataSeqCnt = 0;
static uint32_t      bttfnSessionID = 0;
int                  bttfnHaveTCDSSID = 0;
char                 TCDSSID[8] = { 0 };
uint8_t              TCDpwMarker = 0;
static uint8_t       bttfnReqStatus = 0x52; // Request capabilities, status, speed
static bool          TCDSupportsRemKP = false;
static bool          TCDSupportsNOTData = false;
static bool          TCDSupportsSSID = false;
static bool          bttfnDataNotEnabled = false;
static bool          BTTFNstopGrowInt = false;
static uint32_t      tcdHostNameHash = 0;
static byte          BTTFMCBuf[BTTF_PACKET_SIZE];
static IPAddress     bttfnMcIP(224, 0, 0, 224);
static uint32_t      bttfnSeqCnt[BTTFN_REM_MAX_COMMAND+1] = { 1 };

enum {
    BTTFN_KP_KS_PRESSED,
    BTTFN_KP_KS_HOLD,
};

static int      iCmdIdx = 0;
static int      oCmdIdx = 0;
static uint32_t commandQueue[16] = { 0 };

#ifdef ESP32
/*  "warning: taking address of packed member of 'struct <anonymous>' may 
 *  result in an unaligned pointer value"
 *  "GCC will issue this warning when accessing an unaligned member of 
 *  a packed struct due to the incurred penalty of unaligned memory 
 *  access. However, all ESP chips (on both Xtensa and RISC-V 
 *  architectures) allow for unaligned memory access and incur no extra 
 *  penalty."
 *  https://docs.espressif.com/projects/esp-idf/en/v5.1/esp32s3/migration-guides/release-5.x/5.0/gcc.html
 */
#define GET32(a,b)    *((uint32_t *)((a) + (b)))
#define SET32(a,b,c)  *((uint32_t *)((a) + (b))) = c
#else
#define GET32(a,b)          \
    (((a)[b])            |  \
    (((a)[(b)+1]) << 8)  |  \
    (((a)[(b)+2]) << 16) |  \
    (((a)[(b)+3]) << 24))   
#define SET32(a,b,c)                        \
    (a)[b]       = ((uint32_t)(c)) & 0xff;  \
    ((a)[(b)+1]) = ((uint32_t)(c)) >> 8;    \
    ((a)[(b)+2]) = ((uint32_t)(c)) >> 16;   \
    ((a)[(b)+3]) = ((uint32_t)(c)) >> 24; 
#endif


// Forward declarations ------

static void startIRLearn();
static void endIRLearn(bool restore, bool reinstateSound = true);
static void handleIRinput();
static void handleIRKey(int command);
static void handleRemoteCommand();
static void clearInpBuf();
static int  execute(bool isIR, bool injected);
static void startIRfeedback();
static void endIRfeedback();

static uint16_t getRawSpeed();
static void     setPotSpeed();

static int  switchMusicFolder(uint8_t nmf, bool isSetup = false);

static void timeTravel(bool TCDtriggered, uint16_t P0Dur = P0_DUR, uint16_t P1Dur = 0);
static int convertTCDSpeed(int16_t spd);

static void ttkeyScan();
static void TTKeyPressed();
static void TTKeyHeld();

static void ssStart();
static void ssEnd(bool doSound = true);
static void ssRestartTimer();

static void prepareTT();
static void wakeup();

static void showUserSignal(int num);

bool        contFlux();

static void play_dvolchg();
static void waitAudioDone(bool withIR);

static bool bttfn_connected();
static bool bttfn_trigger_tt();
static bool bttfn_send_command(uint8_t cmd, uint8_t p1, uint8_t p2);
static void bttfn_setup();
static void bttfn_loop_quick();

static void play_startup()
{
    if(evalBool(settings.playStartup)) {
        play_file("/startup.mp3", PA_INTRMUS|PA_ALLOWSD);
        append_flux(FLUX_START);
        fcLEDs.SpecialSignal(FCSEQ_STARTUP);
        fcLEDs.stop(false);
        while(!fcLEDs.SpecialDone()) {
             mydelay(20, false);
        }
    } else {
        fcLEDs.stop(false);
        play_flux(FLUX_START);
    }
}

void main_boot()
{
    // Boot center LED here (is for some reason on after reset)
    #ifdef FC_DBG
    Serial.println("Booting Center LED");
    #endif
    centerLED.begin(CLED_CHANNEL, CLED_FREQ, CLED_RES);

    // Boot FC leds here to have a way to show the user whats going on
    #ifdef FC_DBG
    Serial.println("Booting FC LEDs");
    #endif
    fcLEDs.begin();
}

void main_setup()
{
    Serial.println("Flux Capacitor version " FC_VERSION " " FC_VERSION_EXTRA);

    // Load settings
    loadCurSpeed();
    loadBLLevel();
    loadIdlePat();
    loadIRLock();
    loadPosIRFB();
    loadIRCFB();
    updateConfigPortalIRFBValues();

    playTTsounds = evalBool(settings.playTTsnds);
    
    // Other options
    ssDelay = ssOrigDelay = atoi(settings.ssTimer) * 60 * 1000;    
    useTCDS = evalBool(settings.useTCDS);
    useNM = evalBool(settings.useNM);
    useFPO = evalBool(settings.useFPO);
    bttfnTT = true;
    k9refill = evalBool(settings.k9);

    skipttblanim = evalBool(settings.skipTTBLAnim);

    // Option to disable supplied default IR remote
    if(evalBool(settings.disDIR)) 
        maxIRctrls--;

    // Initialize flux sound modes
    if(playFLUX >= 3) {
        playFLUX = 3;
        fluxTimeout = FLUXM3_SECS*1000;
    } else if(playFLUX == 2) {
        fluxTimeout = FLUXM2_SECS*1000;
    }

    // Swap "box light" <> "GPIO14"
    PLforBL = evalBool(settings.usePLforBL);
    // As long as we "abuse" GPIO14 for the IR feedback,
    // swap it for box light as well
    #if IR_FB_PIN == GPIO_14
    IRFeedBackPin = PLforBL ? BLED_PWM_PIN : GPIO_14;
    #endif

    // Determine if Time Circuits Display is connected
    // by wire and is source of GPIO tt trigger
    TCDbyWire = evalBool(settings.TCDpresent);
    noETTOLead = evalBool(settings.noETTOLead);

    for(int i = 0; i < BTTFN_REM_MAX_COMMAND+1; i++) {
        bttfnSeqCnt[i] = 1;
    }

    // Init IR feedback LED
    pinMode(IRFeedBackPin, OUTPUT);
    digitalWrite(IRFeedBackPin, LOW);

    // Boot remaining display LEDs (but keep them dark)
    #ifdef FC_DBG
    Serial.println("Booting Box LED");
    #endif
    boxLED.begin(BLED_CHANNEL, BLED_FREQ, BLED_RES, PLforBL ? GPIO_14 : 255);

    // Make sure center LED is off
    centerLED.setDC(0);

    // Set up TT button / TCD trigger
    TTKey.attachPress(TTKeyPressed);
    if(!TCDbyWire) {
        // If we have a physical button, we need
        // reasonable values for debounce and press
        TTKey.setTiming(TT_DEBOUNCE, TT_PRESS_TIME, TT_HOLD_TIME);
        TTKey.attachLongPressStart(TTKeyHeld);
    } else {
        // If the TCD is connected, we can go more to the edge
        TTKey.setTiming(5, 50, 100000);
        // Long press ignored when TCD is connected
        // IRLearning-by-TT button only possible if "TCD connected by wire" unset.
    }

    // Power-up use of speed pot
    useSKnob = evalBool(settings.useSknob);
    
    // Set resolution for speed pot
    analogReadResolution(POT_RESOLUTION);
    analogSetWidth(POT_RESOLUTION);

    // Invoke audio file installer if SD content qualifies
    #ifdef FC_DBG
    Serial.println("Probing for audio data on SD");
    #endif
    if(check_NSPA()) {
        showWaitSequence();
        fcBusy = 1;  // Force MP "off" state, if state happens to be sent
        if(prepare_install_sp()) {
            int oldVol = aud_state.curVolume;
            if(!oldVol) aud_state.curVolume = DEFAULT_VOLUME;
            play_file("/_installing.mp3", PA_ALLOWSD);
            waitAudioDone(false);
            aud_state.curVolume = oldVol;
        }
        do_install_sp();
        // We never return here. The ESP is rebooted.
    }

    if(!haveSoundPack) {
        #ifdef FC_DBG
        Serial.println("Matching sound pack not installed");
        #endif
        fcLEDs.SpecialSignal(FCSEQ_NOAUDIO);
        while(!fcLEDs.SpecialDone()) {
            mydelay(100, false);
        }
    } else if(showUpdAvail && updateAvailable()) {
        fcLEDs.SpecialSignal(FCSEQ_UPDAVAIL);
        while(!fcLEDs.SpecialDone()) {
            mydelay(100, false);
        }
    }

    // Init music player (don't check for SD here)
    switchMusicFolder(musFolderNum, true);

    #ifdef FC_DBG
    Serial.println("Booting IR Receiver");
    #endif
    ir_remote.begin();

    fcLEDs.stop(true);
    fcLEDs.setSequence(fluxPat);
    fcLEDs.setOrigMovieSequence(evalBool(settings.origSeq));

    // Set FCLeds to default/saved speed
    if(useSKnob) {
        setPotSpeed();
    } else {
        fcLEDs.setSpeed(lastIRspeed);
    }

    // Set busy to avoid premature bttfn messages
    fcBusy++;

    // Initialize BTTF network
    bttfn_setup();
    bttfn_loop();

    // If "Follow TCD fake power" is set,
    // stay silent and dark

    if(useBTTFN && useFPO && (WiFi.status() == WL_CONNECTED)) {

        FPBUnitIsOn = false;
        tcdFPO = fpoOld = true;
            
        fcLEDs.off();
        boxLED.setDC(0);
        centerLED.setDC(0);

        // Light up IR feedback for 500ms
        startIRfeedback();
        mydelay(500, false);
        endIRfeedback();

        Serial.println("Waiting for TCD fake power on");

    } else {

        // Otherwise boot:
        FPBUnitIsOn = true;
        
        fcLEDs.on();
    
        // Set minimum box light level
        boxLED.setDC(mbllArray[minBLL]);
    
        // Play startup
        play_startup();

        ssRestartTimer();

    }
    
    #ifdef FC_DBG
    Serial.println("main_setup() done");
    #endif

    // Unset busy
    fcBusy--;

    // Delete previous IR input, start fresh
    ir_remote.resume();
}


void main_loop()
{
    unsigned long now = millis();

    // Reset polling interval; will be overruled below if applicable
    bttfnFCPollInt = BTTFN_POLL_INT;

    // Follow TCD fake power
    if(useFPO && (tcdFPO != fpoOld)) {
        if((fpoOld = tcdFPO)) {
            // Power off:
            FPBUnitIsOn = false;
            
            if(TTrunning) {
                fcLEDs.setSpeed(TTSSpd);
            }
            TTrunning = false;
            noIR = false;

            mp_stop(true);
            stopAudio();
            fluxTimer = false;

            if(irFeedBack || irErrFeedBack) {
                endIRfeedback();
                irFeedBack = irErrFeedBack = false;
            }
            
            if(IRLearning) {
                endIRLearn(true, false); // Turns LEDs on, keeps sound off
            }
            triggerIRLN = false;
            
            fcLEDs.off();
            boxLED.setDC(0);
            centerLED.setDC(0);

            flushDelayedSave();
            
        } else {
            // Power on: 
            FPBUnitIsOn = true;
            
            fcLEDs.on();
            boxLED.setDC(mbllArray[minBLL]);

            // Play startup
            play_startup();

            ssRestartTimer();
            ssActive = false;

            #ifdef HAVE_MQTT
            mp_sendStatus();
            #endif

            networkTimeTravel = false;
            doPrepareTT = false;
            doWakeup = false;

            ir_remote.loop();
 
        }
    }
    
    // Discard (incomplete) input from IR after 30 seconds of inactivity
    if(now - lastKeyPressed >= 30*1000) {
        clearInpBuf();
    }

    // Eval flags set in handle_tcd_notification
    if(doPrepareTT) {
        doPrepareTT = false;
        if(FPBUnitIsOn && !IRLearning && !TTrunning) {
            prepareTT();
        }
    }
    if(doWakeup) {
        doWakeup = false;
        if(FPBUnitIsOn && !IRLearning && !TTrunning) {
            wakeup();
        }
    }

    // IR feedback
    if(irErrFeedBack && (now - irErrFeedBackNow > 250)) {
        irErrFeedBackNow = now;
        irErrFBState++;
        if(irErrFBState > 3) {
            irErrFeedBack = false;
            endIRfeedback();
        } else {
            (irErrFBState & 0x01) ? endIRfeedback() : startIRfeedback();
            irErrFeedBack = true; // startIR clears it, so set it again
        }
    }
    if(irFeedBack && now - irFeedBackNow > irFeedBackDur) {
        endIRfeedback();
        irFeedBack = false;
    }

    if(IRLearning) {
        ssRestartTimer();
        if(now - IRFBLearnNow > 200) {
            IRLearnBlink = !IRLearnBlink;
            IRLearnBlink ? endIRfeedback() : startIRfeedback();
            IRFBLearnNow = now;
        }
        if(now - IRLearnNow > 20000) {
            endIRLearn(true);
            #ifdef FC_DBG
            Serial.println("main_loop: IR learning timed out");
            #endif
        }
    }

    // IR Remote loop
    if(FPBUnitIsOn) {
        if(!noIR && ir_remote.loop()) {
            handleIRinput();
        }
        if(!IRLearning) {
            handleRemoteCommand();
        }
    }

    // Eval TCD-provided speed
    // We track speed even when off, so we are immediately
    // up to speed when coming back.
    if(useTCDS) {

        if(tcdSpeed >= 0) {

            if(!bttfnTCDSeqCnt && FPBUnitIsOn && !IRLearning) {
                bttfnFCPollInt = BTTFN_POLL_INT_FAST;
            }

            if(!TTrunning || (TTP2 && fDone)) {

                if(!usingTCDS || (now - lastTCDSchange > 100)) {   // 200
                
                    uint16_t shouldBe = convertTCDSpeed(tcdSpeed);
                    uint16_t isNow = fcLEDs.getSpeed();
                    uint16_t toSet;
    
                    if(shouldBe < 15 && abs(shouldBe - isNow) > 3) {
                        toSet = (shouldBe + isNow) / 2;
                    } else {
                        toSet = shouldBe;
                    }
    
                    if(isNow != toSet) {
                        fcLEDs.setSpeed(toSet);
                    }

                    //Serial.printf("%d %d %d (%d)\n", shouldBe, isNow, toSet, tcdSpeed);

                    lastTCDSchange = now;

                }

                usingTCDS = true;
            }

        } else if(usingTCDS) {
          
            usingTCDS = false;
            if(!useSKnob) {
                if(!TTrunning || (TTP2 && fDone)) {
                    fcLEDs.setSpeed(lastIRspeed);
                } else {
                    TTSSpd = lastIRspeed;
                }
            }
        }
    }
    
    // Poll speed pot
    // We track speed even when off, so we are immediately
    // up to speed when coming back.
    if(useSKnob && !usingTCDS) {
        setPotSpeed();
    }

    // IR learning triggered by IR?
    if(triggerIRLN && (now - triggerIRLNNow > 1000)) {
        triggerIRLN = false;
        if(!TTrunning) {
            isTTKeyHeld = true;
        }
    }

    // TT button evaluation
    ttkeyScan();
    if(isTTKeyHeld) {
        isTTKeyHeld = isTTKeyPressed = false;
        if(FPBUnitIsOn && !TTrunning) {
            if(!IRLearning) {
                ssEnd(false); // No sound restart if user wants IR learning
                startIRLearn();
                #ifdef FC_DBG
                Serial.println("main_loop: IR learning started");
                #endif
            }
        }
    } else if(isTTKeyPressed) {
        isTTKeyPressed = false;
        if(FPBUnitIsOn && !TTrunning) {
            if(!TCDbyWire && ssActive) {
                // First button press when ss is active only deactivates SS
                ssEnd();
            } else if(IRLearning) {
                endIRLearn(true);
                #ifdef FC_DBG
                Serial.println("main_loop: IR learning aborted");
                #endif
            } else {
                if(TCDbyWire) {
                    ssEnd(false);  // let TT() take care of restarting sound
                }
                if(TCDbyWire || !bttfnTT || !bttfn_trigger_tt()) {
                    // P0 parm ignored for stand-alone TT
                    timeTravel(TCDbyWire, noETTOLead ? 0 : ETTO_LEAD);
                }
            }
        }
    }
    
    // Check for BTTFN/MQTT-induced TT
    if(networkTimeTravel) {
        networkTimeTravel = false;
        if(FPBUnitIsOn && !TTrunning) {
            if(!networkAbort) {
                ssEnd(false);  // let TT() take care of restarting sound
                timeTravel(true, networkLead, networkP1);
            }
        }
    }
    
    now = millis();

    // The time travel sequences
    
    if(TTrunning) {

        if(extTT) {

            // ***********************************************************************************
            // TT triggered by TCD (BTTFN, GPIO or MQTT) *****************************************
            // ***********************************************************************************

            if(TTP0) {   // Acceleration - runs for ETTO_LEAD ms by default

                if(!networkAbort && (now - TTstart < P0duration)) {

                    if(TTFInt && (now - TTfUpdNow >= TTFInt)) {
                        fcLEDs.setSpeed(ttramp[ttrampidx++]);
                        if(ttrampidx == ttrampsize) TTFInt = 0;
                        TTfUpdNow = now;
                    }
                             
                } else {

                    TTP0 = false;
                    TTP1 = true;
                    bP1idx = 0;
                    TTstart = now;
                    noIR = true;

                    if(!networkAbort) {

                        if(fcLEDs.getSpeed() != 2) {
                            fcLEDs.setSpeed(2);
                        }
                        
                        if(playTTsounds) {
                            play_file("/travelstart.mp3", PA_INTRMUS|PA_ALLOWSD|PA_DYNVOL);
                        }

                    }
                }
            }
            if(TTP1) {   // Peak/"time tunnel" - ends with pin going LOW or BTTFN/MQTT "REENTRY" (or a long timeout)

                if(((!TCDbyWire && !networkReentry && !networkAbort) || 
                    (TCDbyWire && digitalRead(TT_IN_PIN)))               &&
                   (now - TTstart <  P1_maxtimeout) ) {

                    int t;

                    if((t = centerLED.getDC()) < 255) {
                        t += 2;
                        if(t > 255) t = 255;
                        centerLED.setDC(t);
                    }

                    if(!skipttblanim) {
                        if(bP1Seq[bP1idx] >= 0) {
                            if(now - TTstart > bP1Seq[bP1idx]) {
                                boxLED.setDC(bP1Seq[bP1idx+1]);
                                bP1idx += 2;
                            }
                            TTbUpdNow = now;
                        } else if(now - TTstart < 4800) {
                            if(now - TTbUpdNow > 20) {
                                t = (esp_random() % 255) & 0b11000111;
                                boxLED.setDC(t);
                                TTbUpdNow = now;
                            }
                        } else if(now - TTstart < 5500) {
                            t = boxLED.getDC();
                            if(t) boxLED.setDC(0);
                        } else if((t = boxLED.getDC()) < 255) {
                            t += 1;
                            if(t > 255) t = 255;
                            boxLED.setDC(t);
                        }
                    } else {
                        if((t = boxLED.getDC()) < 255) {
                            t += 1;
                            if(t > 255) t = 255;
                            boxLED.setDC(t);
                        }
                    }

                    if(fcLEDs.getSpeed() != 2) {
                        fcLEDs.setSpeed(2);
                    }
                    
                } else {

                    TTP1 = false;
                    TTP2 = true;
                    cDone = bDone = fDone = false;
                    TTfUpdNow = TTcUpdNow = TTbUpdNow = now;

                    // For TCD-provided speed, let normal loop take
                    // care of returning to "current" speed; here
                    // we only switch down one notch if we were 
                    // at max. Otherwise we set it so that P2
                    // quits to let the loop take care of slowing
                    // down to actual speed
                    if(usingTCDS && tcdSpeed >= 0) {
                        #ifdef FC_DBG
                        Serial.printf("TTP1: usingTCDS && tcdSpeed >= 0: %d\n", tcdSpeed);
                        #endif
                        TTSSpd = fcLEDs.getSpeed();
                        if(TTSSpd == 2) {
                            TTSSpd = 3;
                        }
                    }

                    // If speed is max, we were aborted in P1, so play sound
                    if(!networkAbort || (fcLEDs.getSpeed() == 2)) {
                        if(playTTsounds) {
                            play_file("/timetravel.mp3", PA_INTRMUS|PA_ALLOWSD|PA_DYNVOL);
                        }
                    }
                }
            }
            if(TTP2) {   // Reentry - up to us

                int t;

                if(!cDone && now - TTcUpdNow > 3) {
                    if((t = centerLED.getDC()) > 0) {
                        t -= 1;
                        if(t < 0) t = 0;
                        centerLED.setDC(t);
                        TTcUpdNow = now;
                    } else {
                        cDone = true;
                        centerLED.setDC(0);
                    }
                }

                if(!bDone && now - TTbUpdNow > 2) {
                    if((t = boxLED.getDC()) > mbllArray[minBLL]) {
                        t -= 1;
                        if(t < 0) t = 0;
                        boxLED.setDC(t);
                        TTbUpdNow = now;
                    } else {
                        bDone = true;
                        boxLED.setDC(mbllArray[minBLL]);
                    }
                }

                if(!fDone && now - TTfUpdNow >= 250) {

                    // No pre-calc ramp here, TTSSpd might get adapted
                    // while we run, need to keep an eye on it
                    if((t = fcLEDs.getSpeed()) < TTSSpd) {
                        if(t >= 50)      t += 50;
                        else if(t >= 10) t += 10;
                        else             t++;
                        fcLEDs.setSpeed(t);
                        TTfUpdNow = now;
                    } else {
                        fDone = true;
                        fcLEDs.setSpeed(TTSSpd);
                        if(playTTsounds || (!mpActive && playFLUX == 1)) {
                            append_flux(FLUX_START);
                        }
                    }
                }

                if(cDone && bDone && fDone) {

                    // At very end:
                    TTP2 = false;
                    noIR = false;
                    TTrunning = false;
                    ssRestartTimer();
                    ir_remote.loop();

                }
            }
          
        } else {

            // ****************************************************************************
            // TT triggered by button (if TCD not connected), MQTT or IR ******************
            // ****************************************************************************
          
            if(TTP0) {   // Acceleration - runs for P0_DUR ms

                if(now - TTstart < P0_DUR) {

                    if(TTFInt && (now - TTfUpdNow >= TTFInt)) {
                        fcLEDs.setSpeed(ttramp[ttrampidx++]);
                        if(ttrampidx == ttrampsize) TTFInt = 0;
                        TTfUpdNow = now;
                    }
                             
                } else {

                    if(fcLEDs.getSpeed() != 2) {
                        fcLEDs.setSpeed(2);
                    }

                    TTP0 = false;
                    TTP1 = true;
                    noIR = true;
                    TTstart = now;
                    bP1idx = 0;
                    if(playTTsounds) {
                        play_file("/travelstart.mp3", PA_INTRMUS|PA_ALLOWSD|PA_DYNVOL);
                    }
                }
            }
            
            if(TTP1) {   // Peak/"time tunnel" - runs for P1_DUR ms

                if(now - TTstart < P1_DUR) {

                    int t;

                    if((t = centerLED.getDC()) < 255) {
                        t += 2;
                        if(t > 255) t = 255;
                        centerLED.setDC(t);
                    }

                    if(!skipttblanim) {
                        if(bP1Seq[bP1idx] >= 0) {
                            if(now - TTstart > bP1Seq[bP1idx]) {
                                boxLED.setDC(bP1Seq[bP1idx+1]);
                                bP1idx += 2;
                            }
                            TTbUpdNow = now;
                        } else if(now - TTstart < 4800) {
                            if(now - TTbUpdNow > 20) {
                                t = (esp_random() % 255) & 0b11000111;
                                boxLED.setDC(t);
                                TTbUpdNow = now;
                            }
                        } else if(now - TTstart < 5500) {
                            t = boxLED.getDC();
                            if(t) boxLED.setDC(0);
                        } else if((t = boxLED.getDC()) < 255) {
                            t += 1;
                            if(t > 255) t = 255;
                            boxLED.setDC(t);
                        }
                    } else {
                        if((t = boxLED.getDC()) < 255) {
                            t += 1;
                            if(t > 255) t = 255;
                            boxLED.setDC(t);
                        }
                    }

                    if(fcLEDs.getSpeed() != 2) {
                        fcLEDs.setSpeed(2);
                    }
                    
                } else {

                    boxLED.setDC(255);
                    TTP1 = false;
                    TTP2 = true;
                    cDone = bDone = fDone = false;
                    TTfUpdNow = TTcUpdNow = TTbUpdNow = now;
                    if(playTTsounds) {
                        play_file("/timetravel.mp3", PA_INTRMUS|PA_ALLOWSD|PA_DYNVOL);
                    }
                }
            }
            
            if(TTP2) {   // Reentry - up to us
                
                int t;

                if(!cDone && now - TTcUpdNow > 3) {
                    if((t = centerLED.getDC()) > 0) {
                        t -= 1;
                        if(t < 0) t = 0;
                        centerLED.setDC(t);
                        TTcUpdNow = now;
                    } else {
                        cDone = true;
                        centerLED.setDC(0);
                    }
                }

                if(!bDone && now - TTbUpdNow > 2) {
                    if((t = boxLED.getDC()) > mbllArray[minBLL]) {
                        t -= 1;
                        if(t < 0) t = 0;
                        boxLED.setDC(t);
                        TTbUpdNow = now;
                    } else {
                        bDone = true;
                        boxLED.setDC(mbllArray[minBLL]);
                    }
                }

                if(!fDone && now - TTfUpdNow >= 250) {
                    // No pre-calc ramp here, TTSSpd might get adapted
                    // while we run, need to keep an eye on it
                    if((t = fcLEDs.getSpeed()) < TTSSpd) {
                        if(t >= 50)      t += 50;
                        else if(t >= 10) t += 10;
                        else             t++;
                        fcLEDs.setSpeed(t);
                        TTfUpdNow = now;
                    } else {
                        fDone = true;
                        fcLEDs.setSpeed(TTSSpd);
                        if(playTTsounds || (!mpActive && playFLUX == 1)) {
                            append_flux(FLUX_START);
                        }
                    }
                }

                if(cDone && bDone && fDone) {

                    // At very end:
                    TTP2 = false;
                    noIR = false;
                    TTrunning = false;
                    ssRestartTimer();
                    ir_remote.loop();

                    // Let audio_loop take care of updating MP status

                }
            }
          
        }
    }

    // Follow TCD night mode
    if(useNM && (tcdNM != nmOld)) {
        if(tcdNM) {
            // NM on: Set Screen Saver timeout to 10 seconds
            ssDelay = 10 * 1000;
            fluxNM = true;
        } else {
            // NM off: End Screen Saver; reset timeout to old value
            ssEnd();  // Doesn't do anything if fake power is off
            ssDelay = ssOrigDelay;
            fluxNM = false;
        }
        nmOld = tcdNM;
    }

    // Wake up on RotEnc/Remote speed changes; on GPS only if old speed was <=0
    // Note: This is leads to repeated wakeup()s during TCD's P2.
    if(tcdSpeed != oldTCDSpeed) {
        if(FPBUnitIsOn && !TTrunning && !IRLearning && tcdSpeed >= 0) {
            if((spdIsGPS && oldTCDSpeed <= 0) || spdIsRoR) {
                wakeup();
            }
        }
        oldTCDSpeed = tcdSpeed;
    }

    now = millis();

    // "Screen saver"
    // IRLearning not checked here since timer is
    // reset on every loop iteration.
    if(FPBUnitIsOn) {
        if(!TTrunning && !ssActive && ssDelay && (now - ssLastActivity > ssDelay)) {
            ssStart();
        }
    }

    // Flux auto modes
    if(FPBUnitIsOn) {
        if(fluxTimer && (now - fluxTimerNow > fluxTimeout)) {
            if(playingFlux) {
                stopAudio();
            }
            fluxTimer = false;
        }
    }

    // If network is interrupted, return to stand-alone
    if(useBTTFN) {
        if( !bttfnDataNotEnabled &&
            ((lastBTTFNpacket && (now - lastBTTFNpacket > 30*1000)) ||
             (!BTTFNBootTO && !lastBTTFNpacket && (now - powerupMillis > 60*1000))) ) {
            tcdNM = false;
            tcdFPO = false;
            remoteAllowed = remMode = remHoldKey = false;
            tcdSpeed = -1;
            lastBTTFNpacket = 0;
            BTTFNstartPolling = millis();
            BTTFNstopGrowInt = false;
            BTTFNBootTO = true;
            stop_seg(0); // Stop dialog segment
            pdsNow = 0;
        }
    }

    if(!TTrunning) {
        if(volchgnow && (now - volchgnow > 10000)) {
            // Save volume 10 seconds after last change
            volchgnow = 0;
            saveCurVolume();
        } else if(spdchgnow && (now - spdchgnow > 10000)) {
            // Save speed 10 seconds after last change
            spdchgnow = 0;
            saveCurSpeed();
        } else if(bllchgnow && (now - bllchgnow > 10000)) {
            // Save mbll 10 seconds after last change
            bllchgnow = 0;
            saveBLLevel();
        } else if(irlchgnow && (now - irlchgnow > 10000)) {
            // Save irlock 10 seconds after last change
            irlchgnow = 0;
            saveIRLock();
        } else if(ipachgnow && (now - ipachgnow > 10000)) {
            // Save idle pattern 10 seconds after last change
            ipachgnow = 0;
            saveIdlePat();
        }
    }

    if(!TTrunning && !IRLearning) {
        if(networkAlarm) {
            networkAlarm = false;
            if(evalBool(settings.playALsnd)) {
                play_file("/alarm.mp3", PA_INTRMUS|PA_ALLOWSD|PA_DYNVOL);
                if(FPBUnitIsOn) {
                    append_flux(FLUX_CONTINUE);
                }
            }
            // No special handling for !FPBUnitIsOn needed, when
            // special signal ends, it restores the old state
            fcLEDs.SpecialSignal(FCSEQ_ALARM);
        } else {
            showUserSignal(0);
            showUserSignal(1);
        }
    }

    if(pdsNow) {
        pdsNow = 0;
        if(!TTrunning && !IRLearning && FPBUnitIsOn) {
            ssEnd(false);
            if(!pdsSeg[0]) {
                if(stop_seg(pdsSeg[1])) {
                    append_flux(FLUX_CONTINUE);
                }
            } else {
                uint32_t f = (pdsSeg[0] & 0x0100) ? PA_LOOP : 0;
                float   vf = (float)((uint16_t)pdsSeg[0] >> 9) / 100.0f;
                pdsSeg[0] &= 0x00ff; 
                play_file((const char *)pdsSeg, f|PA_SCSEGS|PA_DCSEGS|PA_DIAGVOL|PA_INTRMUS, vf);
                append_flux(FLUX_CONTINUE);
            }
        }
    }
}

void flushDelayedSave()
{
    if(volchgnow) {
        volchgnow = 0;
        saveCurVolume();
    }

    if(spdchgnow) {
        spdchgnow = 0;
        saveCurSpeed();
    }

    if(bllchgnow) {
        bllchgnow = 0;
        saveBLLevel();
    }

    if(irlchgnow) {
        irlchgnow = 0;
        saveIRLock();
    }

    if(ipachgnow) {
        ipachgnow = 0;
        saveIdlePat();
    }
}

/*
 * Time travel
 */

static void timeTravel(bool TCDtriggered, uint16_t P0Dur, uint16_t P1Dur)
{
    int i = 0, tspd;
    
    if(TTrunning || IRLearning)
        return;

    flushDelayedSave();

    TTrunning = true;

    // All props stop the musicplayer on TT if playTTsounds is true
    // (regardless of whether they are playing sound immediately or not)
    if(playTTsounds) {
        if(mp_stop() || !playingFlux) {
           play_flux(FLUX_START);
        }
        fluxTimer = false;  // Disable timer for tt phase 0
    }
        
    TTstart = TTfUpdNow = millis();
    TTP0 = true;   // phase 0
    TTP1 = TTP2 = false;

    // P1Dur, even if coming from TCD, is not used for timing, 
    // but only to calculate steps and for a max timeout
    if(!P1Dur) {
        P1Dur = TCDtriggered ? P1_DUR_TCD : P1_DUR;
    }
    P1_maxtimeout = P1Dur + 3000;

    TTSSpd = tspd = fcLEDs.getSpeed();

    if(TTSSpd > 50) TTSSpd = TTSSpd / 10 * 10;

    if(TTSSpd != tspd) {
        fcLEDs.setSpeed(TTSSpd);
        tspd = TTSSpd;
    }

    // Calculate ramp for acceleration
    ttrampidx = 0;
    while(tspd >= 100) {
        tspd -= 50;
        ttramp[i++] = tspd;
    }
    while(tspd >= 20) {
        tspd -= 10;
        ttramp[i++] = tspd;
    }
    while(tspd > 3) {
        tspd--;
        if(tspd <= 8) ttramp[i++] = tspd; // Lower ones get twice the attention
        ttramp[i++] = tspd;
    }
    ttramp[i++] = 2;  // 2 reserved for peak, but ok as last step to introduce peak
    ttrampsize = i;
    
    if((extTT = TCDtriggered)) {    
        // TCD-triggered TT (BTTFN, MQTT-pub, GPIO) (synced with TCD)
        P0duration = P0Dur;
        #ifdef FC_DBG
        Serial.printf("P0 duration is %d, steps %d\n", P0duration, i);
        #endif
        if(i > 1) {
            TTFInt = P0duration / (i + 1);
        } else {
            TTFInt = 0;
        }
    } else {              
        // button/IR/MQTT-cmd triggered TT (stand-alone)
        if(i > 1) {
            TTFInt = P0_DUR / (i + 1);
        } else {
            TTFInt = 0;
        }
    }

    // Let audio_loop take care of updating MP status
}

static void global_timetravel()
{
    if(TTrunning || IRLearning) return;

    if(!bttfnTT || !bttfn_trigger_tt()) {
        // P0/P1 parms ignored for stand-alone TT
        timeTravel(false);
    }
}

static int convertTCDSpeed(int16_t spd)
{
    // Speeds 0-87 translate into fc LED speeds IDLE - 3; 88+ => 3 (2 reserved for tt)
    
    int16_t bspd = useSKnob ? lastPotspeed : lastIRspeed;

    return (spd >= 88) ? 3 : ((87 - spd) * (bspd-3) / 87) + 3;
    //return (spd >= 88) ? 3 : ((87 - spd) * (FC_SPD_IDLE-3) / 87) + 3;
}

/*
 * IR remote input handling
 */

static void startIRfeedback()
{
    digitalWrite(IRFeedBackPin, HIGH);
    irFeedBackDur = IR_FEEDBACK_DUR;
    irErrFeedBack = false;
}

static void endIRfeedback()
{
    digitalWrite(IRFeedBackPin, LOW);
}

static void startIRErrFeedback()
{
    startIRfeedback();
    irErrFeedBack = true;
    irErrFeedBackNow = millis();
    irErrFBState = 0;
    irFeedBack = false;
}

static void backupIR()
{
    for(int i = 0; i < NUM_IR_KEYS; i++) {
        backupIRcodes[i] = remote_codes[i][REM_KEYS_LEARNED];
    }
}

static void restoreIRbackup()
{
    for(int i = 0; i < NUM_IR_KEYS; i++) {
        remote_codes[i][REM_KEYS_LEARNED] = backupIRcodes[i];
    }
}

static void startIRLearn()
{
    int16_t segList[2];

    IRLwasActiveM = mp_stop(true);
    stopAudio();
    
    fcLEDs.stop(true);
    fcLEDs.off();
    mydelay(15, false);      // wait for ISR to catch up
    fcLEDs.SpecialSignal(FCSEQ_LEARNSTART);
    
    while(!fcLEDs.SpecialDone()) {
        mydelay(50, true);
    }

    segList[0] = 1;
    segList[1] = 0;
    play_file((const char *)segList, PA_SCSEGS);

    IRLearning = true;
    IRLearnIndex = IRLearnCount = 0;
    IRLearnNow = IRFBLearnNow = millis();
    IRLearnBlink = false;
    backupIR();
    ir_remote.loop();     // Ignore IR received in the meantime
}

static void endIRLearn(bool restore, bool reinstateSound)
{
    fcLEDs.stop(false);
    fcLEDs.on();
    IRLearning = false;
    endIRfeedback();
    if(restore) {
        restoreIRbackup();
    }

    if(reinstateSound) {
        if(IRLwasActiveM) mp_play();
        else              play_flux(FLUX_CONTINUE);
    }

    ir_remote.loop();     // Ignore IR received in the meantime
}

static int irrTri()
{
    int16_t segList[2];
    int b = boxLED.getDC();
    int c = centerLED.getDC();
    int oldVol = aud_state.curVolume;
    bool wasActiveM, wasActiveF;
  
    irrCnt = 0;
    
    fcBusy++;

    wasActiveM = mp_stop(true);
    wasActiveF = playingFlux;
    stopAudio();

    flushDelayedSave();

    if(!oldVol) aud_state.curVolume = DEFAULT_VOLUME;

    boxLED.setDC(0);
    centerLED.setDC(0);
    endIRfeedback();
    irFeedBack = false;
    fcLEDs.SpecialSignal(FCSEQ_BADINP2);

    mydelay(2000, false);

    centerLED.setDC(25);

    mydelay(1000, false);

    segList[0] = 1;
    segList[1] = IRRSEG;
    play_file((const char *)segList, PA_SCSEGS);

    mydelay(4600, false);

    centerLED.setDC(0);

    mydelay(2000, false);

    centerLED.setDC(c);
    boxLED.setDC(b);

    aud_state.curVolume = oldVol;

    fcBusy--;

    if(wasActiveM)      mp_play();
    else if(wasActiveF) play_flux(FLUX_CONTINUE);
    // Let audio_loop take care of updating MP status (if not playing at this point)

    ir_remote.loop(); // Flush IR afterwards

    return irrCnt;
}

static void handleIRinput()
{
    uint32_t myHash = ir_remote.readHash();
    uint16_t i, j;
    bool done = false;

    #ifdef FC_DBG
    Serial.printf("handleIRinput: Received IR code 0x%x\n", myHash);
    #endif

    if(IRLearning) {
        endIRfeedback();
        if(!IRLearnCount++) {
            remote_codes[IRLearnIndex][REM_KEYS_LEARNED] = myHash;
        } else if(remote_codes[IRLearnIndex][REM_KEYS_LEARNED] == myHash) {
            IRLearnIndex++;
            IRLearnCount = 0;
            if(IRLearnIndex == NUM_IR_KEYS) {
                saveIRKeys();
                fcLEDs.SpecialSignal(FCSEQ_LEARNDONE);
                while(!fcLEDs.SpecialDone()) {
                    mydelay(50, true);
                }
                endIRLearn(false);
            }
        } else {
            fcLEDs.SpecialSignal(FCSEQ_BADINP);
            while(!fcLEDs.SpecialDone()) {
               mydelay(50, true);
            }
            endIRLearn(true);
        }
        if(IRLearning) {
            int16_t segList[2];
            fcLEDs.SpecialSignal(FCSEQ_LEARNNEXT);
            while(!fcLEDs.SpecialDone()) {
               mydelay(50, true);
            }
            segList[0] = 1;
            segList[1] = IRLearnCount ? 19 : IRLearnIndex;
            play_file((const char *)segList, PA_SCSEGS);
            IRLearnNow = millis();
        }
        return;
    }

    for(i = 0; i < NUM_IR_KEYS; i++) {
        for(j = 0; j < maxIRctrls; j++) {
            if(remote_codes[i][j] == myHash) {
                #ifdef FC_DBG
                Serial.printf("handleIRinput: key %d\n", i);
                #endif
                handleIRKey(i);
                done = true;
                break;
            }
        }
        if(done) break;
    }
}

static void clearInpBuf()
{
    inputIndex = 0;
    inputBuffer[0] = '\0';
    inputRecord = false;
}

static void recordKey(int key)
{
    if(inputIndex < INPUTLEN_MAX) {
        inputBuffer[inputIndex++] = key + '0';
        inputBuffer[inputIndex] = '\0';
    }
}

/*
static uint8_t read2digs(uint8_t idx)
{
    return ((inputBuffer[idx] - '0') * 10) + (inputBuffer[idx+1] - '0');
}
*/

void doKeySound(int key)
{   
    if(!TTrunning || !playTTsounds) {
        if(play_key(key)) {
            append_flux(FLUX_CONTINUE);
        }
    }
}

void doStopKeySound()
{
    if(stop_key()) {
        if(!ssActive) {
            play_flux(FLUX_CONTINUE);
        }
    }
}

static void doMPPlay()
{
    if(!TTrunning || !playTTsounds) {
        mp_play();
    }
}

static void doMPStop()
{
    if(mp_stop()) {
        if(!TTrunning && !ssActive) {
            play_flux(FLUX_CONTINUE);
        }
    }
}

static void doMPNext()
{
    if(!TTrunning || !playTTsounds) {
        mp_next(mpActive);
    }
}

static void doMPPrev()
{
    if(!TTrunning || !playTTsounds) {
        mp_prev(mpActive);
    }
}

static void doKey1()
{
    doKeySound(1);
}
static void doKey2()
{
    doMPPrev();
}
static void doKey3()
{
    doKeySound(3);
}
static void doKey4()
{
    doKeySound(4);
}
static void doKey5()
{
    if(!TTrunning || !playTTsounds) {
        if(mpActive) {
            doMPStop();
        } else {
            doMPPlay();
        }
    }
}
static void doKey6()
{
    doKeySound(6);
}
static void doKey7()
{
    doKeySound(7);
}
static void doKey8()
{
    doMPNext();
}
static void doKey9()
{
    doKeySound(9);
}

static void handleIRKey(int key)
{
    int doInpReaction = 0;
    bool tempIRShowPosFBDisplay = irShowPosFBDisplay;
    bool tempIRShowCmdFBDisplay = irShowCmdFBDisplay;
    unsigned long now = millis();

    if(ssActive) {
        if(!irLocked || key == 11) {
            ssEnd();
            return;
        }
    }

    if(!irLocked) {
        ssRestartTimer();
      
        startIRfeedback();
        irFeedBack = true;
        irFeedBackNow = now;
    }
    lastKeyPressed = now;
        
    // If we are in "recording" mode, just record and bail
    if(inputRecord && key >= 0 && key <= 9) {
        recordKey(key);
        if(!irLocked && tempIRShowCmdFBDisplay && !TTrunning) {
            uint8_t t = strlen(inputBuffer);
            if(t > 6) t = 6;
            fcLEDs.SpecialSignal(FCSEQ_CMDSTRT+t);
        }
        return;
    } else if(remMode) {
        // Remote mode for TCD keypad: 
        // (Must not be started while irlocked - user wouldn't be able to unlock IR)
        if(key == 11) {   // # quits
            remMode = remHoldKey = false;
            clearInpBuf();  // Relevant if initiated by TCD (3095)
            bttfn_send_command(BTTFN_REMCMD_KP_BYE, 0, 0);
            if(!TTrunning) {
                fcLEDs.SpecialSignal(FCSEQ_REMEND);
            } else {
                irFeedBackDur = 1000;
            }
        } else if(key == 10) {   // * means the following key is "held" on TCD keypad
            remHoldKey = true;
        } else {
            uint8_t rkey = (key >= 0 && key <= 9) ? key + '0' : ((key == 16) ? 'E' : 0);
            if(rkey) {
                bttfn_send_command(BTTFN_REMCMD_KP_KEY, rkey, remHoldKey ? BTTFN_KP_KS_HOLD : BTTFN_KP_KS_PRESSED);
            }
            remHoldKey = false;
        }
        return;
    }
    
    switch(key) {
    case 0:                           // 0: time travel
        if(irLocked) return;
        global_timetravel();
        break;
    case 1:                           // 1: Play key1.mp3
        if(irLocked) return;
        doKey1();
        break;
    case 2:                           // 2: MusicPlayer: prev
        if(irLocked) return;
        doKey2();
        break;
    case 3:                           // 3: Play key3.mp3
        if(irLocked) return;
        doKey3();
        break;
    case 4:                           // 4: Play key4.mp3
        if(irLocked) return;
        doKey4();
        break;
    case 5:                           // 5: MusicPlayer: start/stop
        if(irLocked) return;
        doKey5();
        break;
    case 6:                           // 6: Play key6.mp3
        if(irLocked) return;
        doKey6();
        break;
    case 7:                           // 7: Play key7.mp3
        if(irLocked) return;
        doKey7();
        break;
    case 8:                           // 8: MusicPlayer: next
        if(irLocked) return;
        doKey8();
        break;
    case 9:                           // 9: Play key9.mp3 / IR: key9 or "REFILL" for dash gauges
        if(irLocked) return;
        if(k9refill) {
            bttfn_send_command(BTTFN_REMCMD_DGREFILL, 0, 0);
        } else {
            doKey9();
        }
        break;
    case 10:                          // * - start code input
        clearInpBuf();
        inputRecord = true;
        if(!irLocked && tempIRShowCmdFBDisplay && !TTrunning) {
            fcLEDs.SpecialSignal(FCSEQ_CMDSTRT);
        }
        break;
    case 11:                          // # - abort code input
        clearInpBuf();
        if(!irLocked && tempIRShowCmdFBDisplay) {
            fcLEDs.SpecialSignal(0);
        }
        break;
    case 12:                          // arrow up: inc vol
        if(irLocked) return;
        if(aud_state.curVolume != 255) {
            if(inc_vol()) {
                volWasChanged();
            }
            play_volchg();
        } else doInpReaction = -11;
        break;
    case 13:                          // arrow down: dec vol
        if(irLocked) return;
        if(aud_state.curVolume != 255) {
            if(dec_vol()) {
                volWasChanged();
            }
            play_volchg();
        } else doInpReaction = -11;
        break;
    case 14:                          // arrow left: dec chase speed
        if(irLocked) return;
        if(!decIRSpeed()) doInpReaction = -11;
        break;
    case 15:                          // arrow right: inc chase speed
        if(irLocked) return;
        if(!incIRSpeed()) doInpReaction = -11;
        break;
    case 16:                          // ENTER: Execute code command
        doInpReaction = execute(true, false);
        clearInpBuf();
        if(!doInpReaction) {
            if(!irLocked && tempIRShowPosFBDisplay && !TTrunning) {
                fcLEDs.SpecialSignal(0);
            }
        }
        break;
    default:
        if(!irLocked) {
            doInpReaction = -1;
        }
    }

    if(doInpReaction < 0) {
        if(doInpReaction < -10 || TTrunning) {
            startIRErrFeedback();
        } else {
            switch(doInpReaction) {
            case -3: 
                fcLEDs.SpecialSignal(FCSEQ_NOMUSIC);
                break;
            default:  
                fcLEDs.SpecialSignal(FCSEQ_BADINP);
            }
        }
    } else if(doInpReaction) {
        irFeedBackDur = 1000;
        if(!TTrunning) {
            switch(doInpReaction) {
            case 2:
                fcLEDs.SpecialSignal(FCSEQ_REMSTART);
                break;
            default:
                tempIRShowPosFBDisplay |= irShowPosFBDisplay;
                if(tempIRShowPosFBDisplay) {
                    fcLEDs.SpecialSignal(FCSEQ_IROK);
                } else if(tempIRShowCmdFBDisplay) {
                    fcLEDs.SpecialSignal(0);
                }
            }
        }
    }
}

static void handleRemoteCommand()
{
    uint32_t command = commandQueue[oCmdIdx];
    int      doInpReaction = 0;
    bool     injected = false;

    if(!command)
        return;

    commandQueue[oCmdIdx] = 0;
    oCmdIdx++;
    oCmdIdx &= 0x0f;

    if(command & 0x80000000) {
        injected = true;
        command &= ~0x80000000;
        // Allow user to use IR sequence or TCD code
        if(command >= 3000 && command <= 3999) {
            command -= 3000;
        } else if(command >= 3000000 && command <= 3999999) {
            command -= 3000000;
        }
        if(!command) return;
    }

    // End screen-saver (with sound)
    ssEnd();

    // Some translation
    if(command < 10) {
      
        // <10 are translated to direct-key-actions.
        switch(command) {
        case 1:
            doKey1();
            break;
        case 2:
            doKey2();
            break;
        case 3:
            doKey3();
            break;
        case 4:
            doKey4();
            break;
        case 5:
            doKey5();
            break;
        case 6:
            doKey6();
            break;
        case 7:
            doKey7();
            break;
        case 8:
            doKey8();
            break;
        case 9:
            doKey9();
            break;
        }

        return;
        
    }

    // Backup current IR input buffer
    memcpy(inputBackup, inputBuffer, sizeof(inputBuffer));

    sprintf(inputBuffer, "%d", command);

    doInpReaction = execute(false, injected);

    // Restore current IR input buffer
    memcpy(inputBuffer, inputBackup, sizeof(inputBuffer));

    // Remote commands do not show generic positive IR feedback
    if(doInpReaction < 0) {
        if(doInpReaction < -10 || TTrunning) {
            startIRErrFeedback();
        } else {
            switch(doInpReaction) {
            case -3: 
                fcLEDs.SpecialSignal(FCSEQ_NOMUSIC);
                break;
            default:  
                fcLEDs.SpecialSignal(FCSEQ_BADINP);
            }
        }
    } else if(doInpReaction == 2) {
        if(!TTrunning) {
            fcLEDs.SpecialSignal(FCSEQ_REMSTART);
        }
    }

    ssRestartTimer();
}

static int execute(bool isIR, bool injected)
{
    int  doInpReaction = 0;
    bool isIRLocked = (isIR && !injected) ? irLocked : false;
    bool oldRestoreToFact = restoreToFact;
    int  cmd = atoi(inputBuffer);
    unsigned long now = millisNonZero();

    switch(strlen(inputBuffer)) {

    case 1:
        if(!isIRLocked) {
            doInpReaction = -1;
        }
        break;

    case 2:
        if(cmd >= 10 && cmd <= 19) {              // *10-*19 Set idle pattern
            if(!isIRLocked) {
                setFluxPattern(cmd - 10);
                doInpReaction = 1;
            }
        } else if(cmd >= 20 && cmd <= 23) {       // *20-*23 Flux sound mode
            if(!isIRLocked) {
                if(!TTrunning) {
                    setFluxMode(cmd - 20);
                    doInpReaction = 1;
                } else doInpReaction = -1;
            }
        } else if(cmd >= 30 && cmd <= 33) {       // *30-*33: Set flux relative volume level
            if(!isIRLocked) {
                setFluxLevel(cmd - 30);
                volWasChanged(false);
                doInpReaction = TTrunning ? -1 : 1;
            }
        } else {
            switch(cmd) {
            case 62:                              // *62  enable/disable "positive IR feedback" on display
                if(!isIRLocked) {
                    if(!TTrunning) {
                        irShowPosFBDisplay = !irShowPosFBDisplay;
                        savePosIRFB();
                        updateConfigPortalIRFBValues();
                        doInpReaction = 1;
                    } else doInpReaction = -1;
                }
                break;
            case 63:                              // *63  enable/disable "command entry IR feedback" on display
                if(!isIRLocked) {
                    if(!TTrunning) {
                        irShowCmdFBDisplay = !irShowCmdFBDisplay;
                        saveIRCFB();
                        updateConfigPortalIRFBValues();
                        doInpReaction = 1;
                    } else doInpReaction = -1;
                }
                break;
            case 70:                              // *70 lock/unlock ir
                if(remMode) {
                    // Need to quit remote mode before locking ir
                    // (Use case: Enter 3070 on TCD keypad during remMode)
                    remMode = remHoldKey = false;                    
                    bttfn_send_command(BTTFN_REMCMD_KP_BYE, 0, 0);
                }
                irLocked = !irLocked;
                irlchgnow = now;
                storeIRLock();
                if(!irLocked && isIR) {
                    // Start IR feedback here, since wasn't done before
                    startIRfeedback();
                    irFeedBack = true;
                    irFeedBackNow = now;
                }
                doInpReaction = 1;
                break;
            case 71:                              // *71 Taken by SID IR lock sequence
                // Stay silent
                break;
            case 77:                              // *77 Restart WiFi after entering Power Save
                if(isIR && !isIRLocked && !TTrunning && !injected) {
                    bool wasActiveM = false, wasActiveF = false, waitShown = false;
                    if(wifiOnWillBlock()) {
                        wasActiveM = mp_stop();
                        wasActiveF = playingFlux;
                        stopAudio();
                        showWaitSequence();
                        waitShown = true;
                        flushDelayedSave();
                    }
                    // Enable WiFi / even if in AP mode / with CP
                    wifiOn(0, true, false);
                    if(waitShown) endWaitSequence();
                    else doInpReaction = 1;
                    // Restart mp/flux if active before
                    if(wasActiveM)      mp_play();
                    else if(wasActiveF) play_flux(FLUX_CONTINUE);
                    if(waitShown) ir_remote.loop(); // Flush IR afterwards
                } else {
                    doInpReaction = -1;
                }
                break;
            case 80:                              // *80 set default speed
                if(!isIRLocked) {
                    doInpReaction = resetIRSpeed() ? 1 : -1;
                }
                break;
            case 81:                              // *81 Toggle knob use for LED speed
                if(!isIRLocked) {
                    if(!TTrunning) {
                        useSKnob = !useSKnob;
                        if(!useSKnob && !usingTCDS) {
                            fcLEDs.setSpeed(lastIRspeed);
                        }
                        doInpReaction = 1;
                    } else doInpReaction = -1;
                }
                break;
            case 85:
                if(!TTrunning && !isIRLocked) {
                    play_file("/fluxing.mp3", PA_INTRMUS, playFLUX ? fluxLevel : 1.0f);
                    append_flux(FLUX_CONTINUE);
                }
                break;
            case 90:                              // *90 say IP address
                if(!isIRLocked) {
                    if(!TTrunning) {
                        uint8_t a, b, c, d;
                        char ipbuf[16];
                        int16_t segList[1+(3*3)+3];
                        int j = 1;
                        int oldVol = aud_state.curVolume;

                        fcBusy++;

                        bool wasActiveM = mp_stop(true);
                        bool wasActiveF = playingFlux;
                        stopAudio();
                        
                        flushDelayedSave();

                        showWaitSequence();
                        
                        #ifdef HAVE_MQTT
                        // mp_stop(true) sends status, so no apparent need for this
                        //if(!wasActiveM) mp_sendStatus();
                        #endif

                        if(!oldVol) aud_state.curVolume = DEFAULT_VOLUME;
                        
                        wifi_getIP(a, b, c, d);
                        sprintf(ipbuf, "%d.%d.%d.%d", a, b, c, d);

                        for(int i = 0; i < strlen(ipbuf); i++) {
                            if(ipbuf[i] == '.')
                                segList[j++] = 17;
                            else 
                                segList[j++] = ipbuf[i] - '0';
                        }
                        segList[0] = j - 1;

                        play_file((const char *)segList, PA_SCSEGS);
                        
                        waitAudioDone(false);
                        waitAudioDone(false);
                        waitAudioDone(false);

                        aud_state.curVolume = oldVol;

                        endWaitSequence();

                        fcBusy--;

                        if(wasActiveM)      mp_play(); 
                        else if(wasActiveF) play_flux(FLUX_CONTINUE);
                        // Let audio_loop take care of updating MP status (if not playing at this point)

                        ir_remote.loop(); // Flush IR afterwards

                    } else doInpReaction = -1;
                }
                break;
            case 95:                              // *95  enter TCD keypad remote control mode
                if(!irLocked) {                   //      yes, 'irLocked', not 'isIRLocked' - must not be entered while IR is locked
                    if(!TTrunning) {
                        if(bttfn_connected() && remoteAllowed && !tcdIsBusy) {
                            remMode = true;
                            remHoldKey = false;
                            doInpReaction = 2;
                        } else {
                            doInpReaction = -1;
                        }
                    } else doInpReaction = -1;
                }
                break;
            case 97:                              // 3097 quits TCD keypad remote control mode
                if(!isIR) {                       //      command not possible through IR, naturally
                    if(remMode) {
                        remMode = remHoldKey = false;
                        bttfn_send_command(BTTFN_REMCMD_KP_BYE, 0, 0);
                        if(!TTrunning) {
                            // Signal triggered here because command can't come
                            // through IR, and remote commands do not show
                            // positive IR feedback.
                            fcLEDs.SpecialSignal(FCSEQ_REMEND);
                        }
                    }
                } else doInpReaction = -1;
                break;    
            default:                              // *50 - *59 Set music folder number
                if(!isIRLocked) {
                    if(!TTrunning) {
                        if(cmd >= 50 && cmd <= 59 && haveSD) {
                            doInpReaction = switchMusicFolder(cmd - 50);
                        } else {
                            doInpReaction = -1;
                        }
                    } else doInpReaction = -1;
                }
            }
        }
        break;

    case 3:
        if(!isIRLocked) {
            if(cmd >= 300 && cmd <= 399) {
                cmd -= 300;                              // *300-*320/*399: Set fixed volume level / enable knob
                doInpReaction = 1;
                if(cmd == 99) {
                    aud_state.curVolume = 255;
                    volWasChanged();
                    play_volchg();
                } else if(cmd <= VOL_LEVELS - 1) {
                    aud_state.curVolume = cmd;
                    volWasChanged();
                    play_volchg();
                } else {
                    doInpReaction = -1;
                }
            } else if(cmd >= 800 && cmd <= (800 + VOL_LEVELS - 1)) {
                if(!TTrunning || !playTTsounds) {
                    cmd -= 800;                         // *800-*820: Set dialog volume level
                    doInpReaction = 1;
                    if(dialogVol != cmd) {
                        dialogVol = cmd;
                        volWasChanged(false);
                    }
                    if(dialogVol > 0) play_dvolchg();
                } else doInpReaction = -1;
            } else if(cmd >= 400 && cmd <= 404) {       // *400-*404 box light level
                if(!TTrunning) {
                    minBLL = cmd - 400;
                    boxLED.setDC(mbllArray[minBLL]);
                    bllchgnow = now;
                    storeBLLevel();
                    doInpReaction = 1;
                } else doInpReaction = -1;
            } else if(cmd >= 501 && cmd <= 509) {       // *501-*509 play keyX
                if(!TTrunning) {
                    doKeySound(cmd - 500);
                    doInpReaction = 1;
                } else doInpReaction = -1;
            } else {
                if(!TTrunning) {
                    switch(cmd) {
                    case 222:                             // *222/*555 Disable/enable shuffle
                    case 555:
                        mp_makeShuffle((cmd == 555));
                        if(haveMusic) {
                            doInpReaction = 1;
                        } else doInpReaction = -1;
                        break;
                    case 888:                             // *888 go to song #0
                        if(haveMusic) {
                            mp_gotonum(0, true);
                            doInpReaction = 1;
                        } else doInpReaction = -1;
                        break;
                    case 990:                             // *990/991: Disable/enable car mode
                    case 991:
                        if(!injected) {
                            bool ocm = carMode;
                            doInpReaction = 1;        
                            if(cmd == 991) {
                                if(*settings.cm_ssid) carMode = true;
                                else doInpReaction = -1;
                            } else {
                                carMode = false;
                            }
                            if(ocm != carMode) {
                                saveCarMode();
                                if(isIR && irShowPosFBDisplay) {
                                    fcLEDs.SpecialSignal(FCSEQ_IROK);
                                    delay(1000);
                                }
                                prepareReboot();
                                delay(1000);
                                esp_restart();
                            }
                        }
                        break;
                    default:                              
                        doInpReaction = -1;
                    }
                } else doInpReaction = -1;
            }
        }
        break;

    case 4:                                               // 1000 - 9999 MQTT/DB commands
        if(!isIR && !injected) {
                  
            cmd -= 1000;
            
            switch(cmd) {
            case 0:
                incIRSpeed();
                break;
            case 1:
                decIRSpeed();
                break;
            case 2:
                resetIRSpeed();
                break;
            case 3:
                // Trigger stand-alone Time Travel
                // P0/P1 parms ignored for stand-alone TT
                timeTravel(false);
                break;
            case 5:
            case 6:
            case 7:
            case 8:
                if(!TTrunning) {
                    setFluxMode(cmd - 5);
                }
                break;
            case 13: 
                doMPPlay();
                break;
            case 14:
                doMPStop();
                break;
            case 15:
                doMPNext();
                break;
            case 16:
                doMPPrev();
                break;
            case 19:
                doStopKeySound();
                break;
            case 24:
                #ifdef HAVE_MQTT
                mp_sendStatus(1);
                #endif
                break;
            case 8999:
                global_timetravel();
                break;
            }
        }

        break;
        
    case 5:
        if(!isIRLocked) {

            bool temp = true;

            switch(cmd) {
            case 53280:
                temp = false;
                // fall through
            case 53281:
                showUpdAvail = temp;
                saveUpdAvail();
                doInpReaction = 1;
                break;
            case 64738:
                if(!injected) {
                    if(isIR && irShowPosFBDisplay) {
                        fcLEDs.SpecialSignal(FCSEQ_IROK);
                        delay(1000);
                    }
                    prepareReboot();
                    delay(1000);
                    esp_restart();
                }
                // fall through
            default:
                doInpReaction = -1;
            }
        }
        break;

    case 6:
        if(!isIRLocked) {
            if(!TTrunning) {                                // *888xxx go to song #xxx
                if(cmd / 1000 == 888) {
                    if(haveMusic) {
                        int num = cmd - 888000;
                        num = mp_gotonum(num, true);
                        doInpReaction = 1;
                    } else doInpReaction = -1;
                } else if(!injected) {
                    if(cmd / 10 == 12345) {
                        bool reb = false;
                        switch(inputBuffer[5]) {
                        case '6':                           // *123456ok deletes FC-AP password (and reboots if applicable)
                            doInpReaction = 1;
                            if(settings.appw[0]) {
                                settings.appw[0] = 0;
                                write_settings();
                                if(wifiInAPMode) reb = true;
                            }
                            break;
                        case '7':                           // *123457ok deletes static IP config (and reboots if applicable)
                            doInpReaction = 1;
                            reb = deleteIpSettings();
                            break;
                        default:
                            doInpReaction = -1;
                        }
                        flushDelayedSave();
                        if(reb) {
                            if(isIR && irShowPosFBDisplay) {
                                fcLEDs.SpecialSignal(FCSEQ_IROK);
                                delay(1000);
                            }
                            prepareReboot();
                            delay(1000);
                            esp_restart();
                        }
                    } else if(cmd == 654321) {
                        deleteIRKeys();                   // *654321ok deletes learned IR remote
                        for(int i = 0; i < NUM_IR_KEYS; i++) {
                            remote_codes[i][REM_KEYS_LEARNED] = 0;
                        }
                        doInpReaction = 1;
                    } else if(cmd == 987654) {
                        triggerIRLN = true;               // *987654ok initates IR learning
                        triggerIRLNNow = millis();
                        doInpReaction = 1;
                    } else if(cmd == 397159) {
                        if(!restoreToFact) {              // *397159ok restores factory defaults
                            restoreToFact = true;         // (needs to be entered twice)
                            doInpReaction = 1;
                        } else {
                            if(isIR && irShowPosFBDisplay) {
                                fcLEDs.SpecialSignal(FCSEQ_IROK);
                                delay(1000);
                            }
                            resettofactorydefault();
                            prepareReboot();
                            delay(1000);
                            esp_restart();
                        }
                    } else {
                        doInpReaction = -1;
                    }
                } else {
                   doInpReaction = -1;
                }
            } else doInpReaction = -1;
        }
        break;

    default:
        if(!isIRLocked) {
            doInpReaction = -1;
        }
    }

    if(!TTrunning && (doInpReaction == -1)) {
        if(++irrCnt >= 3) doInpReaction = irrTri();
    } else irrCnt = 0;

    if(oldRestoreToFact == restoreToFact)
        restoreToFact = false;
    
    return doInpReaction;
}

/*
 * Speed pot
 */

static uint16_t getRawSpeed()
{
    long avg = 0, avg1 = 0, avg2 = 0;
    long raw;

    raw = analogRead(SPEED_PIN);

    if(raw > (1<<POT_RESOLUTION)-1)
        raw = (1<<POT_RESOLUTION)-1;

    //Serial.printf("raw %d\n", raw);

    if(anaReadCount > 1) {
      
        rawSpd[rawSpdIdx] = raw;

        if(anaReadCount < SPD_SMOOTH_SIZE) {
        
            avg = 0;
            for(int i = rawSpdIdx; i > rawSpdIdx - anaReadCount; i--) {
                avg += rawSpd[i & (SPD_SMOOTH_SIZE-1)];
            }
            avg /= anaReadCount;
            anaReadCount++;

        } else {

            for(int i = rawSpdIdx; i > rawSpdIdx - anaReadCount; i--) {
                if(i & 1) { 
                    avg1 += rawSpd[i & (SPD_SMOOTH_SIZE-1)];
                } else {
                    avg2 += rawSpd[i & (SPD_SMOOTH_SIZE-1)];
                }
            }
            avg1 = round((float)avg1 / (float)(SPD_SMOOTH_SIZE/2));
            avg2 = round((float)avg2 / (float)(SPD_SMOOTH_SIZE/2));
            avg = (abs(avg1-prev_avg) < abs(avg2-prev_avg)) ? avg1 : avg2;
            
            prev_avg = avg;
        }
        
    } else {
      
        anaReadCount++;
        rawSpd[rawSpdIdx] = avg = prev_avg = prev_raw = prev_raw2 = raw;
        
    }

    rawSpdIdx++;
    rawSpdIdx &= (SPD_SMOOTH_SIZE-1);

    prev_raw2 = prev_raw;
    prev_raw = raw;

    return (uint16_t)avg;
} 

static void setPotSpeed()
{
    unsigned long now = millis();
    
    if(IRLearning)
        return;

    if(!TTrunning || (TTP2 && fDone)) {

        if(!startSpdPot || (now - startSpdPot > 200)) {
    
            uint16_t spd = getRawSpeed() / (((1 << POT_RESOLUTION) - 1) / POT_GRAN);
            if(spd > POT_GRAN - 1) spd = POT_GRAN - 1;
            lastPotspeed = spd = potSpeeds[spd];
            if(fcLEDs.getSpeed() != spd) {
                fcLEDs.setSpeed(spd);
            }
            
            startSpdPot = now;
        }
    }
}

/*
 * Switch music folder
 */
 
static int switchMusicFolder(uint8_t nmf, bool isSetup)
{
    bool wasActive = false;
    bool waitShown = false;
    int  doSuccessSignal = 1;

    if(nmf > 9) return -1;
    
    if((musFolderNum != nmf) || isSetup) {
        
        fcBusy++;
        
        if(!isSetup) {
            musFolderNum = nmf;
            // Initializing the MP can take a while;
            // need to stop all audio before calling
            // mp_init()
            wasActive = playingFlux;
            mp_stop(true);
            stopAudio();
        }
        if(haveSD) {
            if(mp_checkForFolder(musFolderNum) == -1) {
                doSuccessSignal = false;
                flushDelayedSave();
                showWaitSequence();
                waitShown = true;
                play_file("/renaming.mp3", PA_INTRMUS|PA_ALLOWSD);
                waitAudioDone(false);
            }
        }
        if(!isSetup) {
            saveMusFoldNum();
        }
        mprensigold = 0;
        mp_init(isSetup);
        if(waitShown) {
            endWaitSequence();
        }
        if(!isSetup) {
            if(wasActive) play_flux(FLUX_CONTINUE);
            ir_remote.loop(); // Flush IR afterwards
        }

        fcBusy--;

        // Let audio_loop take care of updating MP status
    }

    if(!haveMusic) doSuccessSignal = -3;

    return doSuccessSignal;
}

void showMPRProgress(int perc)
{
    if(perc >= 100) perc = 99;
    else if(perc < 0) perc = 0;

    uint8_t mprensig = FCSEQ_PROG1 + (perc * 100 / 1666);

    if(mprensigold != mprensig) {   
        fcLEDs.SpecialSignal(mprensig);
        mprensigold = mprensig;
    }
}

/*
 * Helpers
 */

bool decIRSpeed()
{
    if(!useSKnob && !TTrunning) {
        int16_t tempi = lastIRspeed;
        if(tempi >= 100) tempi = tempi / 10 * 10;
        if(tempi >= 130)     tempi += 20;
        else if(tempi >= 90) tempi += 10;
        else if(tempi >= 15) tempi += 5;
        else if(tempi >= 1)  tempi++;
        if(tempi > FC_SPD_MIN) tempi = FC_SPD_MIN;
        if(!usingTCDS) {
            fcLEDs.setSpeed(tempi);
        }
        lastIRspeed = tempi;
        spdchgnow = millisNonZero();
        storeCurSpeed();
        return true;
    }
    return false;
}

bool incIRSpeed()
{
    if(!useSKnob && !TTrunning) {
        int16_t tempi = lastIRspeed;
        if(tempi >= 100) tempi = tempi / 10 * 10;
        if(tempi >= 150)      tempi -= 20;
        else if(tempi >= 100) tempi -= 10;
        else if(tempi >= 20)  tempi -= 5;
        else if(tempi > 1)    tempi--;
        if(tempi < FC_SPD_MAX) tempi = FC_SPD_MAX;
        if(!usingTCDS) {
            fcLEDs.setSpeed(tempi);
        }
        lastIRspeed = tempi;
        spdchgnow = millisNonZero();
        storeCurSpeed();
        return true;
    }
    return false;
}

bool resetIRSpeed()
{
    if(!useSKnob && !TTrunning) {
        if(!usingTCDS) {
            fcLEDs.setSpeed(FC_SPD_IDLE);
        }
        lastIRspeed = FC_SPD_IDLE;
        spdchgnow = millisNonZero();
        storeCurSpeed();
        return true;
    }
    return false;
}

void setFluxPattern(uint8_t i)
{
    fluxPat = i;
    fcLEDs.setSequence(i);
    ipachgnow = millisNonZero();
    storeIdlePat();
}

void showWaitSequence()
{
    fcLEDs.SpecialSignal(FCSEQ_WAIT);
}

void endWaitSequence()
{
    fcLEDs.SpecialSignal(0);
}

void showCopyError()
{
    fcLEDs.SpecialSignal(FCSEQ_ERRCOPY);
}

static void showUserSignal(int num)
{
    // num = 0 or 1
    if(networkUserSignal[num]) {
        uint8_t cs = fcLEDs.getSpecialSignal();
        if(cs != FCSEQ_USER1 && cs != FCSEQ_USER2 && cs != FCSEQ_ALARM) {
            networkUserSignal[num]--;
            fcLEDs.SpecialSignal(!num ? FCSEQ_USER1 : FCSEQ_USER2);
            if(play_usersnd(num)) {
                if(FPBUnitIsOn) {
                    append_flux(FLUX_CONTINUE);
                }
            }
        }
    }
}

void exLEDsOff()
{
    centerLED.setDC(0);
    boxLED.setDC(0);
}

void allOff()
{
    fcLEDs.off();
    exLEDsOff();
}

void prepareReboot()
{
    fcBusy = 1;
    mp_stop(true);
    stopAudio();
    wifiMDNSGoodBye();
    allOff();
    endIRfeedback();
    flushDelayedSave();
    delay(500);
    unmount_fs();
    delay(100);
}

void populateIRarray(uint32_t *irkeys, int index)
{
    for(int i = 0; i < NUM_IR_KEYS; i++) {
        remote_codes[i][index] = irkeys[i]; 
    }
}

void copyIRarray(uint32_t *irkeys, int index)
{
    for(int i = 0; i < NUM_IR_KEYS; i++) {
        irkeys[i] = remote_codes[i][index];
    }
}

static void ttkeyScan()
{
    TTKey.scan();  // scan the tt button
}

static void TTKeyPressed()
{
    isTTKeyPressed = true;
}

static void TTKeyHeld()
{
    isTTKeyHeld = true;
}

// "Screen saver"

static void ssStart()
{
    if(ssActive)
        return;

    if(playingFlux) {
        stopAudio();
    }
    fluxTimer = false;

    fcLEDs.off();
    boxLED.setDC(0);

    ssActive = true;
}

static void ssRestartTimer()
{
    ssLastActivity = millis();
}

static void ssEnd(bool doSound)
{
    if(!FPBUnitIsOn)
        return;
        
    ssRestartTimer();
    
    if(!ssActive)
        return;

    fcLEDs.on();
    boxLED.setDC(mbllArray[minBLL]);

    ssActive = false;

    if(doSound) {
        if(!mpActive) {
            // Start Flux sound only if it should go permanently.
            // Ending the screen saver is per-se no event where we
            // start 30/60 flux mode.
            // The parm to play_flux does not really matter.
            if(playFLUX == 1) {
                play_flux(FLUX_START);
            }
        }
    }
}

bool ssIsActive()
{
    return ssActive;
}

static void prepareTT()
{
    // Stop dialog segment
    stop_seg(0);

    // From this point on, we consider the flux sound as
    // member of "time travel sounds".

    if(playTTsounds) {
        // If we are to play TT sounds, we start the flux sound 
        // and thereby stop the music player.
        // If no flux sound is to be played, mp keeps running.
        // (Flux sound has priority)
        ssEnd(false);
        if(playFLUX) {
            if(mp_stop() || !playingFlux) {
                // Start with timer restart as this
                // is an event for 30/60 flux mode
                play_flux(FLUX_START);
            } else {
                // Restart timer if already playing
                startFluxTimer();
            }
        }
    } else {
        // We don't play TT sounds: End screen saver and
        // start flux sound if to be played permanently,
        // unless mp is active. In other words: We don't
        // treat this as a 30/60 flux mode event.
        // (mp has priority)
        ssEnd();
    }
}

// Wakeup: Sent by TCD upon entering dest date,
// return from tt, triggering delayed tt via ETT.
// Also called when GPS/RotEnc/Remote speed is changed
static void wakeup()
{
    // Clear here since this is called from two
    // places, no need to execute this twice
    doWakeup = false;

    // Wakeup is an event that triggers 30/60 flux mode.
    // MP, if active, has priority however.
    
    // End screen saver (without sound)
    ssEnd(false);

    // Start flux sound unless mp is active
    // (mp has priority)
    if(!mpActive && playFLUX) {
        if(!playingFlux) {
            // Don't interrupt ongoing sound, append it instead.
            if(checkAudioDone()) {
                play_flux(FLUX_START);
            } else if(!flux_pending()) {
                append_flux(FLUX_START);
            }
        } else {
            startFluxTimer();
        }
    }
}

// Flux sound mode
// Might be called while ss is active (via MQTT)
// Is never called if fake-powered-off
void setFluxMode(int mode)
{
    bool nf = (mode != playFLUX);
    unsigned long now = millis();
    
    switch(mode) {
    case 0:
        playFLUX = 0;
        fluxTimer = false;
        if(playingFlux) {
            stopAudio();
        }
        break;
    case 1:
        playFLUX = 1;
        fluxTimer = false;
        if(!mpActive && !playingFlux) {
            append_flux(FLUX_START);
        }
        break;
    case 2:
    case 3:
        playFLUX = mode;
        fluxTimeout = (mode == 2) ? FLUXM2_SECS*1000 : FLUXM3_SECS*1000;
        if(playingFlux) {
            fluxTimerNow = now;
            fluxTimer = true;
        }
        break;
    }

    if(nf) volWasChanged(false);
}

void startFluxTimer()
{
    if(playFLUX >= 2) {
        fluxTimer = true;
        fluxTimerNow = millis();
    }
}

bool contFlux()
{
    switch(playFLUX) {
    case 0:
        return false;
    case 1:
        return true;
    case 2:
    case 3:
        return fluxTimer;
    }

    return false;
}

void volWasChanged(bool actualVol)
{
    volchgnow = millisNonZero();
    storeCurVolume();
    #ifdef HAVE_MQTT
    if(actualVol) mp_sendStatus();
    #endif
}

void play_volchg()
{
    if(playingFlux)
        return;
    if(mpActive)
        return;
    if(!audioFreeExpVolChg())
        return;
    play_file("/volchg.mp3", PA_VOLCHG|PA_ALLOWSD);
}

static void play_dvolchg()
{
    const int16_t segs[2] = { 1, 30 };

    mp_stop(true);
    stopAudio();
                
    play_file((const char *)segs, PA_SCSEGS|PA_DCSEGS|PA_DIAGVOL|PA_VOLCHG);
    if(FPBUnitIsOn) {
        append_flux(FLUX_CONTINUE);
    }
}

static void waitAudioDone(bool withIR)
{
    int timeout = 400;

    while(!checkAudioDone() && timeout--) {
        mydelay(10, withIR);
    }
}

/*
 *  Do this whenever we are caught in a while() loop
 *  This allows other stuff to proceed
 *  withIR is needed for shorter delays; it allows
 *  filtering out repeated keys. If IR is flushed
 *  after the delay, withIR is not needed.
 */
static void myloop(bool withIR)
{
    wifi_loop();
    audio_loop();
    bttfn_loop_quick();
    if(withIR) ir_remote.loop();
}

/*
 * MyDelay:
 * Calls myloop() periodically
 */
void mydelay(unsigned long mydel, bool withIR)
{
    unsigned long startNow = millis();
    myloop(withIR);
    while(millis() - startNow < mydel) {
        delay(10);
        myloop(withIR);
    }
}

unsigned long millisNonZero()
{
    unsigned long now = millis();
    if(!now) now--;
    return now;
}

/*
 * Basic Telematics Transmission Framework (BTTFN)
 */

static bool check_packet(uint8_t *buf)
{
    // Basic validity check
    if(memcmp(buf, BTTFUDPHD, 4))
        return false;

    uint8_t a = 0;
    for(int i = 4; i < BTTF_PACKET_SIZE - 1; i++) {
        a += buf[i] ^ 0x55;
    }

    return (buf[BTTF_PACKET_SIZE - 1] == a);
}

bool addCmdQueue(uint32_t command)
{
    if(!command) return false;

    if(commandQueue[iCmdIdx])
        return false;

    commandQueue[iCmdIdx] = command;
    iCmdIdx++;
    iCmdIdx &= 0x0f;

    return true;
}

static void bttfn_eval_response(uint8_t *buf, bool checkCaps)
{
    if(checkCaps && (buf[5] & 0x40)) {
        bttfnReqStatus &= ~0x40;     // Do no longer poll capabilities
        if(buf[31] & 0x01) {
            bttfnReqStatus &= ~0x02; // Do no longer poll speed, comes over multicast
        }
        TCDSupportsRemKP = !!(buf[31] & 0x08);
        if(buf[31] & 0x10) {
            TCDSupportsNOTData = true;
            TCDSupportsSSID = !!(buf[31] & 0x40);
        }
    }

    if(buf[5] & 0x02) {
        tcdSpeed = (int16_t)(buf[18] | (buf[19] << 8));
        if(tcdSpeed > 88) tcdSpeed = 88;
        if(!(spdIsRoR = !!(buf[26] & (0x80|0x20)))) {    // Speed is from RotEnc or Remote
            if((buf[31] & 0x80) && (buf[32] & 0x02)) {
                spdIsGPS = !!(buf[34] & 0x01);
            } else {
                spdIsGPS = true;
            }
        } else {
            spdIsGPS = false;
        }
    }

    if(buf[5] & 0x10) {
        tcdNM  = !!(buf[26] & 0x01);
        tcdFPO = !!(buf[26] & 0x02);   // 1 means fake power off
        remoteAllowed = (buf[26] & 0x08) ? TCDSupportsRemKP : false;
        tcdIsBusy = !!(buf[26] & 0x10);
        if(!remoteAllowed || tcdIsBusy) remMode = remHoldKey = false;
    } else {
        tcdNM = false;
        tcdFPO = false;
        remoteAllowed = remMode = remHoldKey = false;
    }

    if(!bttfnHaveTCDSSID && !checkCaps && TCDSupportsSSID) {
        bttfnHaveTCDSSID = 1;
        memcpy((void *)TCDSSID, (void *)&buf[41], 6);
        TCDSSID[6] = buf[18];
        TCDpwMarker = buf[19] & 0x01;
    }
}

static void handle_tcd_notification(uint8_t *buf)
{
    uint32_t seqCnt;

    // Note: This might be called while we are in a
    // wait-delay-loop. Best to just set flags here
    // that are evaluated synchronously (=later).
    // Do not mess with display, input, etc.

    #ifdef FC_DBG_NET
    Serial.printf("Notification 0x%x %d\n", buf[5], buf[5] & 0x7f);
    #endif

    if(buf[5] & BTTFN_NOT_DATA) {
        if(TCDSupportsNOTData) {
            bttfnDataNotEnabled = true;
            bttfnLastNotData = millis();
            seqCnt = GET32(buf, 27);
            if(bttfnSessionID && (bttfnSessionID != seqCnt)) {
                lastBTTFNKA = bttfnLastNotData - BTTFN_KA_INTERVAL + (BTTFN_KA_OFFSET*1000);
                bttfnTCDDataSeqCnt = 1;
                bttfnHaveTCDSSID = 0;
            }
            bttfnSessionID = seqCnt;
            seqCnt = GET32(buf, 6);
            if(seqCnt > bttfnTCDDataSeqCnt || seqCnt == 1) {
                #ifdef FC_DBG_NET
                Serial.println("Valid NOT_DATA packet received");
                #endif
                bttfn_eval_response(buf, false);
            } else {
                #ifdef FC_DBG_NET
                Serial.printf("Out-of-sequence NOT_DATA packet received %d %d\n", seqCnt, bttfnTCDDataSeqCnt);
                #endif
            }
            bttfnTCDDataSeqCnt = seqCnt;
        }
        return;
    }
    
    switch(buf[5]) {
    case BTTFN_NOT_SPD:
        seqCnt = GET32(buf, 12);
        if(seqCnt > bttfnTCDSeqCnt || seqCnt == 1) {
            spdIsGPS = spdIsRoR =  false;
            switch(buf[8] | (buf[9] << 8)) {
            case BTTFN_SSRC_GPS:
                spdIsGPS = true;
                break;
            case BTTFN_SSRC_ROTENC:
            case BTTFN_SSRC_REM:
                spdIsRoR = true;
                break;
            case BTTFN_SSRC_P1:
                // If packets come out-of-order, we might
                // get this one before TTrunning, and we
                // don't want the loop to switch to
                // usingTCDS only because of P1 speed
                if(!TTrunning) return;
                // fall through
            default:
                break;
            }
            tcdSpeed = (int16_t)(buf[6] | (buf[7] << 8));
            #ifdef FC_DBG_NET
            Serial.printf("Spd Not %d %d\n", tcdSpeed, buf[8] | (buf[9] << 8));
            #endif
            if(tcdSpeed > 88) tcdSpeed = 88;
        } else {
            #ifdef FC_DBG_NET
            Serial.printf("Out-of-sequence packet received from TCD %d %d\n", seqCnt, bttfnTCDSeqCnt);
            #endif
        }
        bttfnTCDSeqCnt = seqCnt;
        break;
    case BTTFN_NOT_PREPARE:
        // Prepare for TT. Comes at some undefined point,
        // an undefined time before the actual tt, and
        // may not come at all.
        // We disable our Screen Saver and start the flux
        // sound (if to be played)
        // We don't ignore this if TCD is connected by wire,
        // because this signal does not come via wire.
        doPrepareTT = true;
        break;
    case BTTFN_NOT_TT:
        // Trigger Time Travel (if not running already)
        // Ignore command if TCD is connected by wire
        if(!TCDbyWire && !TTrunning && !IRLearning && !fcBusy) {
            networkTimeTravel = true;
            networkReentry = networkAbort = false;
            networkLead = buf[6] | (buf[7] << 8);
            networkP1 = buf[8] | (buf[9] << 8);
        }
        break;
    case BTTFN_NOT_REENTRY:
        // Start re-entry (if TT currently running)
        // Ignore command if TCD is connected by wire
        if(!TCDbyWire) {
            if(TTrunning) networkReentry = true;
            else networkTimeTravel = false;
        }
        break;
    case BTTFN_NOT_ABORT_TT:
        // Abort TT (if TT currently running)
        // Ignore command if TCD is connected by wire
        if(!TCDbyWire && (TTrunning || networkTimeTravel)) {
            networkAbort = true;
        }
        break;
    case BTTFN_NOT_ALARM:
        networkAlarm = true;
        break;
    case BTTFN_NOT_FLUX_CMD:
        if(!fcBusy) {
            addCmdQueue(GET32(buf, 6));
        }
        break;
    case BTTFN_NOT_WAKEUP:
        doWakeup = true;
        break;
    case BTTFN_NOT_INFO:
        {
            uint16_t tcdi1 = buf[6] | (buf[7] << 8);
            uint16_t tcdi2 = buf[8] | (buf[9] << 8);
            if(tcdi1 & BTTFN_TCDI1_EXT) {
                tcdNM  = !!(tcdi1 & BTTFN_TCDI1_NM);
                tcdFPO = !!(tcdi1 & BTTFN_TCDI1_OFF);
            }
            remoteAllowed = !(tcdi1 & BTTFN_TCDI1_NOREMKP);
            tcdIsBusy = !!(tcdi2 & BTTFN_TCDI2_BUSY);
            if(!remoteAllowed || tcdIsBusy) remMode = remHoldKey = false;
        }
        break;
    case BTTFN_NOT_PDS:
        pdsNow = millisNonZero();
        pdsSeg[0] = (int16_t)((buf[7] << 8) | buf[6]);
        pdsSeg[1] = (int16_t)((buf[9] << 8) | buf[8]);
        pdsSeg[2] = (int16_t)((buf[11] << 8) | buf[10]);
        break;
    }
}

// Check for pending MC packet and parse it
static bool bttfn_checkmc()
{
    int psize = fcMcUDP->parsePacket();

    if(!psize)
        return false;

    // This returns true as long as a packet was received
    // regardless whether it was for us or not. Point is
    // to clear the receive buffer.
    
    fcMcUDP->read(BTTFMCBuf, BTTF_PACKET_SIZE);

    #ifdef FC_DBG_NET
    Serial.printf("Received multicast packet from %s\n", fcMcUDP->remoteIP().toString());
    #endif

    if(haveTCDIP) {
        if(bttfnTcdIP != fcMcUDP->remoteIP())
            return true;
    } else {
        // Do not use tcdHostNameHash; let DISCOVER do its work
        // and wait for a result.
        #ifdef FC_DBG_NET
        Serial.println("Ignoring ahead of discovery");
        #endif
        return true;
    }

    if(!check_packet(BTTFMCBuf))
        return true;

    if((BTTFMCBuf[4] & 0x4f) == (BTTFN_VERSION | 0x40)) {

        // A notification from the TCD
        handle_tcd_notification(BTTFMCBuf);
    
    }

    return true;
}

// Check for pending packet and parse it
static void BTTFNCheckPacket()
{
    unsigned long mymillis = millisNonZero();
    
    int psize = fcUDP->parsePacket();
    if(!psize) {
        if(!bttfnDataNotEnabled && BTTFNPacketDue) {
            if((mymillis - BTTFNTSRQAge) > BTTFN_RESPONSE_TO) {
                // Packet timed out
                BTTFNPacketDue = false;
                // Immediately trigger new request for
                // the first 10 timeouts, after that
                // the new request is only triggered
                // in greater intervals via bttfn_loop().
                if(haveTCDIP && BTTFNfailCount < 10) {
                    BTTFNfailCount++;
                    BTTFNUpdateNow = 0;
                }
            }
        }
        return;
    }
    
    fcUDP->read(BTTFUDPBuf, BTTF_PACKET_SIZE);

    if(!check_packet(BTTFUDPBuf))
        return;

    if((BTTFUDPBuf[4] & 0x4f) == (BTTFN_VERSION | 0x40)) {

        // A notification from the TCD
        handle_tcd_notification(BTTFUDPBuf);

    } else {

        // (Possibly) a response packet

        if(GET32(BTTFUDPBuf, 6) != BTTFUDPID)
             return;

        // Response marker missing or wrong version, bail
        if((BTTFUDPBuf[4] & 0x8f) != (BTTFN_VERSION | 0x80))
            return;

        BTTFNfailCount = 0;
    
        // If it's our expected packet, no other is due for now
        BTTFNPacketDue = false;

        if(BTTFUDPBuf[5] & 0x80) {
            if(!haveTCDIP) {
                bttfnTcdIP = fcUDP->remoteIP();
                haveTCDIP = true;
                #ifdef FC_DBG_NET
                Serial.printf("Discovered TCD IP %d.%d.%d.%d\n", bttfnTcdIP[0], bttfnTcdIP[1], bttfnTcdIP[2], bttfnTcdIP[3]);
                #endif
            } else {
                #ifdef FC_DBG_NET
                Serial.println("Internal error - received unexpected DISCOVER response");
                #endif
            }
        }

        // TCD did register us, so use current millis as
        // baseline for KEEP_ALIVE (lastBTTFNKA)
        lastBTTFNpacket = lastBTTFNKA = mymillis;

        bttfn_eval_response(BTTFUDPBuf, true);
    }
}

static void BTTFNPreparePacketTemplate()
{
    memset(BTTFUDPTBuf, 0, BTTF_PACKET_SIZE);

    // ID
    memcpy(BTTFUDPTBuf, BTTFUDPHD, 4);

    // Tell the TCD about our hostname
    // 13 bytes total. If hostname is longer, last in buf is '.'
    memcpy(BTTFUDPTBuf + 10, settings.hostName, 13);
    if(strlen(settings.hostName) > 13) BTTFUDPTBuf[10+12] = '.';

    BTTFUDPTBuf[10+13] = BTTFN_TYPE_FLUX;

    // Version, MC-marker, ND-marker, DC-marker
    BTTFUDPTBuf[4] = BTTFN_VERSION | BTTFN_SUP_MC | BTTFN_SUP_ND | BTTFN_SUP_DB;
    BTTFUDPTBuf[39] = checkDC();
    
    // Remote-ID
    SET32(BTTFUDPTBuf, 35, myRemID);                 
}

static void BTTFNPreparePacket()
{
    memcpy(BTTFUDPBuf, BTTFUDPTBuf, BTTF_PACKET_SIZE);                
}

static void BTTFNDispatch()
{
    uint8_t a = 0;
    for(int i = 4; i < BTTF_PACKET_SIZE - 1; i++) {
        a += BTTFUDPBuf[i] ^ 0x55;
    }
    BTTFUDPBuf[BTTF_PACKET_SIZE - 1] = a;

    if(haveTCDIP) {
        fcUDP->beginPacket(bttfnTcdIP, BTTF_DEFAULT_LOCAL_PORT);
    } else {
        #ifdef FC_DBG_NET
        Serial.printf("Sending multicast (hostname hash %x)\n", tcdHostNameHash);
        #endif
        fcUDP->beginPacket(bttfnMcIP, BTTF_DEFAULT_LOCAL_PORT + 1);
    }
    fcUDP->write(BTTFUDPBuf, BTTF_PACKET_SIZE);
    fcUDP->endPacket();
}

// Send a new data request
static bool BTTFNSendRequest()
{
    BTTFNPacketDue = false;

    BTTFNUpdateNow = millisNonZero();

    if(WiFi.status() != WL_CONNECTED) {
        BTTFNWiFiUp = false;
        return false;
    }

    BTTFNWiFiUp = true;

    // Send new packet
    BTTFNPreparePacket();
    
    // Serial
    BTTFUDPID = (uint32_t)millis();
    SET32(BTTFUDPBuf, 6, BTTFUDPID);

    // Request flags
    BTTFUDPBuf[5] = bttfnReqStatus;

    if(!haveTCDIP) {
        BTTFUDPBuf[5] |= 0x80;
        SET32(BTTFUDPBuf, 31, tcdHostNameHash);
    }

    BTTFNDispatch();

    BTTFNTSRQAge = millis();
    
    BTTFNPacketDue = true;
    
    return true;
}

static unsigned long BTTFNCalcPollInterval()
{
    if(!lastBTTFNpacket) {
        // We never received anything. Grow polling interval
        if(!BTTFNstopGrowInt) {
            unsigned long pollingTime = millis() - BTTFNstartPolling;
            if(pollingTime < 5*60*1000) {
                return BTTFN_POLL_INT;
            } else if(pollingTime < 10*60*1000) {
                return BTTFN_POLL_INT * 3;
            } else if(pollingTime < 30*60*1000) {
                return BTTFN_POLL_INT * 6;
            }
            BTTFNstopGrowInt = true;
        }
        return BTTFN_POLL_INT * 30;
    }

    return bttfnFCPollInt;
}

static bool bttfn_connected()
{
    if(!useBTTFN)
        return false;

    if(!haveTCDIP)
        return false;

    if(WiFi.status() != WL_CONNECTED)
        return false;

    if(!lastBTTFNpacket)
        return false;

    return true;
}

static bool bttfn_trigger_tt()
{
    if(!bttfn_connected())
        return false;

    if(TTrunning || IRLearning || tcdIsBusy)
        return false;

    BTTFNPreparePacket();

    // Trigger BTTFN-wide TT
    BTTFUDPBuf[5] = 0x80;

    BTTFNDispatch();

    return true;
}

static bool bttfn_send_command(uint8_t cmd, uint8_t p1, uint8_t p2)
{
    if(!remoteAllowed && (cmd <= BTTFN_REM_MAX_COMMAND))
        return false;
        
    if(!bttfn_connected())
        return false;

    BTTFNPreparePacket();
    
    //BTTFUDPBuf[5] = 0x00; // 0 already

    if(cmd <= BTTFN_REM_MAX_COMMAND) {
        SET32(BTTFUDPBuf, 6, bttfnSeqCnt[cmd]);     // Seq counter
        bttfnSeqCnt[cmd]++;
        if(!bttfnSeqCnt[cmd]) bttfnSeqCnt[cmd]++;
    }

    BTTFUDPBuf[25] = cmd;                           // Cmd + parms
    BTTFUDPBuf[26] = p1;
    BTTFUDPBuf[27] = p2;

    BTTFNDispatch();

    #ifdef FC_DBG_NET
    Serial.printf("Sent command %d\n", cmd);
    #endif

    BTTFNLastCmdSent = millisNonZero();

    return true;
}

static void bttfn_setup()
{
    useBTTFN = false;

    // string empty? Disable BTTFN.
    if(!settings.tcdIP[0]) {
        k9refill = false;
        return;
    }

    haveTCDIP = isIp(settings.tcdIP);
    
    if(!haveTCDIP) {
        tcdHostNameHash = 0;
        unsigned char *s = (unsigned char *)settings.tcdIP;
        for ( ; *s; ++s) tcdHostNameHash = 37 * tcdHostNameHash + tolower(*s);
    } else {
        bttfnTcdIP.fromString(settings.tcdIP);
    }
    
    fcUDP = &bttfUDP;
    fcUDP->begin(BTTF_DEFAULT_LOCAL_PORT);

    fcMcUDP = &bttfMcUDP;
    fcMcUDP->beginMulticast(bttfnMcIP, BTTF_DEFAULT_LOCAL_PORT + 2);

    BTTFNPreparePacketTemplate();
    
    BTTFNfailCount = 0;
    BTTFNstartPolling = millis();
    useBTTFN = true;
}

void bttfn_loop()
{
    if(!useBTTFN)
        return;

    int t = 100;
    
    while(bttfn_checkmc() && t--) {}

    unsigned long now = millisNonZero();
            
    BTTFNCheckPacket();

    if(bttfnDataNotEnabled) {
        if(now - lastBTTFNKA > BTTFN_KA_INTERVAL) {
            if(!BTTFNLastCmdSent || (now - BTTFNLastCmdSent > (BTTFN_KA_INTERVAL/2))) {
                bttfn_send_command(BTTFN_REMCMD_KEEPALIVE, 0, 0);
                #ifdef FC_DBG_NET
                Serial.println("Sent KEEP-ALIVE");
                #endif
            } else {
                #ifdef FC_DBG_NET
                Serial.println("Skipped KEEP-ALIVE");
                #endif
            }
            BTTFNLastCmdSent = 0;
            do {
                lastBTTFNKA += BTTFN_KA_INTERVAL;
            } while(now - lastBTTFNKA >= BTTFN_KA_INTERVAL);
        }
        if(now - bttfnLastNotData > BTTFN_DATA_TO) {
            // Return to polling if no NOT_DATA for too long
            bttfnDataNotEnabled = false;
            bttfnTCDDataSeqCnt = 1;
            // Re-do DISCOVER, TCD might have got new IP address
            if(tcdHostNameHash) haveTCDIP = false;
            // Don't assume TCD comes back with same SSID/pwMarker
            bttfnHaveTCDSSID = 0;
            // Avoid immediate return to stand-alone in main_loop()
            lastBTTFNpacket = now;
            #ifdef FC_DBG_NET
            Serial.println("NOT_DATA timeout, returning to polling");
            #endif
        }
    } else if(!BTTFNPacketDue) {
        // If WiFi status changed, trigger immediately
        if(!BTTFNWiFiUp && (WiFi.status() == WL_CONNECTED)) {
            BTTFNUpdateNow = 0;
        }
        if((!BTTFNUpdateNow) || (now - BTTFNUpdateNow > BTTFNCalcPollInterval())) {
            BTTFNSendRequest();
        }
    }
}

static void bttfn_loop_quick()
{
    if(!useBTTFN)
        return;
    
    int t = 100;
    
    while(bttfn_checkmc() && t--) {}
}
