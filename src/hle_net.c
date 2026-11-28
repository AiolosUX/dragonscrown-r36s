/* SPDX-License-Identifier: GPL-2.0-or-later
 * Offline replies for networking, PSN, trophies and common dialogs, plus
 * system settings. The handheld version is a single-player offline game:
 * the network is reported as disconnected and the user as signed out of
 * PSN, so the game skips online features. Trophy unlocks are accepted and
 * ignored for now.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hle.h"

static int hle_ok(void) { return 0; }

/* ---- network ------------------------------------------------------------ */

#define NETCTL_STATE_DISCONNECTED 0

static int hle_sceNetCtlInetGetState(int *state)
{
    *state = NETCTL_STATE_DISCONNECTED;
    return 0;
}

static int hle_sceNetCtlAdhocGetState(int *state)
{
    *state = NETCTL_STATE_DISCONNECTED;
    return 0;
}

static uint16_t hle_sceNetHtons(uint16_t v) { return (uint16_t)((v >> 8) | (v << 8)); }

/* ---- PSN ---------------------------------------------------------------- */

#define NP_SERVICE_STATE_SIGNED_OUT 1

static int hle_sceNpGetServiceState(int *state)
{
    *state = NP_SERVICE_STATE_SIGNED_OUT;
    return 0;
}

/* SceNpId: online id {char data[16]; char term; char dummy[3]}, opt[8],
 * reserved[8]: 36 bytes. */
static int hle_sceNpManagerGetNpId(char *npid)
{
    memset(npid, 0, 36);
    memcpy(npid, "Player", 6);
    return 0;
}

/* SceNpCountryCode {char data[2]; char term; char padding[1];} */
static int hle_sceNpManagerGetAccountRegion(char *country, int *language)
{
    memset(country, 0, 4);
    memcpy(country, "us", 2);
    if (language)
        *language = 1; /* English (US) */
    return 0;
}

static int hle_sceNpManagerGetContentRatingFlag(int *restricted, int *age)
{
    if (restricted)
        *restricted = 0;
    if (age)
        *age = 0;
    return 0;
}

static int hle_sceNpManagerGetChatRestrictionFlag(int *restricted)
{
    *restricted = 0;
    return 0;
}

/* ---- trophies ----------------------------------------------------------- */

static int hle_sceNpTrophyCreateContext(int *ctx)
{
    *ctx = 1;
    return 0;
}

static int hle_sceNpTrophyCreateHandle(int *handle)
{
    *handle = 1;
    return 0;
}

/* SceNpTrophyFlagArray holds 128 bits. */
static int hle_sceNpTrophyGetTrophyUnlockState(int ctx, int handle,
                                               uint32_t *flags,
                                               uint32_t *count)
{
    if (flags)
        memset(flags, 0, 16);
    if (count)
        *count = 0;
    return 0;
}

static int hle_sceNpTrophyUnlockTrophy(int ctx, int handle, int id,
                                       int *platinum)
{
    if (platinum)
        *platinum = -1; /* no platinum unlocked */
    return 0;
}

/* ---- common dialogs ----------------------------------------------------- */

#define DIALOG_STATUS_FINISHED 2
#define DIALOG_RESULT_OK 0
#define DIALOG_RESULT_USER_CANCELED 1

static int hle_dialog_finished(void) { return DIALOG_STATUS_FINISHED; }

static int hle_sceNpTrophySetupDialogGetResult(int32_t *result)
{
    memset(result, 0, 4 + 128);
    result[0] = DIALOG_RESULT_OK;
    return 0;
}

/* The network check dialog asks the user to connect; we answer as if they
 * cancelled it. */
static int hle_sceNetCheckDialogGetResult(int32_t *result)
{
    result[0] = DIALOG_RESULT_USER_CANCELED;
    return 0;
}

/* Text input dialog. There is no on-screen keyboard here, so the dialog
 * finishes on the next status poll as if the player pressed Enter. The
 * answer is the dialog's preset text, else DCRT_IME_TEXT, else a short
 * default, so prompts that need some text (the resurrection message) go on.
 * SceImeDialogParam: maxTextLength at +44, initialText at +48 and
 * inputTextBuffer at +52 (UTF-16). */
#define IME_BUTTON_ENTER 2
#define DIALOG_STATUS_RUNNING 1

static int g_ime_state; /* 0 none, 1 running, 2 finished */

static int hle_sceImeDialogInit(const uint8_t *param)
{
    if (!param)
        return 0x80020003; /* invalid argument */
    uint32_t max = *(const uint32_t *)(param + 44);
    const uint16_t *init =
        (const uint16_t *)(uintptr_t)*(const uint32_t *)(param + 48);
    uint16_t *out = (uint16_t *)(uintptr_t)*(const uint32_t *)(param + 52);
    if (out && max) {
        uint32_t n = 0;
        if (init)
            for (; n < max && init[n]; n++)
                out[n] = init[n];
        if (!n) {
            const char *s = getenv("DCRT_IME_TEXT");
            if (!s || !*s)
                s = "Good luck!";
            for (; n < max && s[n]; n++)
                out[n] = (uint8_t)s[n];
        }
        out[n < max ? n : max] = 0;
    }
    fprintf(stderr, "[dcrt] ime: text dialog opened (answers at once, max %u chars)\n", max);
    g_ime_state = DIALOG_STATUS_RUNNING;
    return 0;
}

static int hle_sceImeDialogGetStatus(void)
{
    if (g_ime_state == DIALOG_STATUS_RUNNING)
        g_ime_state = DIALOG_STATUS_FINISHED;
    return g_ime_state;
}

/* SceImeDialogResult {int result; int button; char reserved[28];} */
static int hle_sceImeDialogGetResult(int32_t *result)
{
    if (!result)
        return 0x80020003;
    memset(result, 0, 36);
    result[1] = IME_BUTTON_ENTER;
    return 0;
}

static int hle_sceImeDialogTerm(void)
{
    g_ime_state = 0;
    return 0;
}

/* ---- system settings ---------------------------------------------------- */

#define PARAM_ID_LANG 1
#define PARAM_ID_ENTER_BUTTON 2
#define PARAM_ID_USERNAME 3
#define LANG_ENGLISH_US 1
#define ENTER_BUTTON_CROSS 1

static int hle_sceAppUtilSystemParamGetInt(int id, int *value)
{
    switch (id) {
    case PARAM_ID_LANG: *value = LANG_ENGLISH_US; break;
    case PARAM_ID_ENTER_BUTTON: *value = ENTER_BUTTON_CROSS; break;
    default: *value = 0; break;
    }
    return 0;
}

static int hle_sceAppUtilSystemParamGetString(int id, char *buf, uint32_t size)
{
    if (!buf || !size)
        return 0;
    const char *s = id == PARAM_ID_USERNAME ? "Player" : "";
    strncpy(buf, s, size - 1);
    buf[size - 1] = 0;
    return 0;
}

/* SceAppUtilAppEventParam {int type; uint8_t dat[1024];}. Type 0: none. */
static int hle_sceAppUtilReceiveAppEvent(void *param)
{
    memset(param, 0, 4 + 1024);
    return 0;
}

const HleNamed hle_net_table[] = {
    HLE_AS("SceNet", "sceNetInit", hle_ok),
    HLE_AS("SceNet", "sceNetTerm", hle_ok),
    HLE("SceNet", sceNetHtons),
    HLE_AS("SceNet", "sceNetNtohs", hle_sceNetHtons),
    HLE_AS("SceNetCtl", "sceNetCtlInit", hle_ok),
    HLE_AS("SceNetCtl", "sceNetCtlTerm", hle_ok),
    HLE("SceNetCtl", sceNetCtlInetGetState),
    HLE("SceNetCtl", sceNetCtlAdhocGetState),
    HLE_AS("SceNetCtl", "sceNetCtlCheckCallback", hle_ok),
    HLE_AS("SceNpManager", "sceNpInit", hle_ok),
    HLE_AS("SceNpManager", "sceNpTerm", hle_ok),
    HLE("SceNpManager", sceNpGetServiceState),
    HLE("SceNpManager", sceNpManagerGetNpId),
    HLE("SceNpManager", sceNpManagerGetAccountRegion),
    HLE("SceNpManager", sceNpManagerGetContentRatingFlag),
    HLE("SceNpManager", sceNpManagerGetChatRestrictionFlag),
    HLE_AS("SceNpCommon", "sceNpAuthInit", hle_ok),
    HLE_AS("SceNpCommon", "sceNpAuthTerm", hle_ok),
    HLE_AS("SceNpBasic", "sceNpBasicInit", hle_ok),
    HLE_AS("SceNpBasic", "sceNpBasicTerm", hle_ok),
    HLE_AS("SceNpBasic", "sceNpBasicCheckCallback", hle_ok),
    HLE_AS("SceNpTrophy", "sceNpTrophyInit", hle_ok),
    HLE_AS("SceNpTrophy", "sceNpTrophyTerm", hle_ok),
    HLE("SceNpTrophy", sceNpTrophyCreateContext),
    HLE_AS("SceNpTrophy", "sceNpTrophyDestroyContext", hle_ok),
    HLE("SceNpTrophy", sceNpTrophyCreateHandle),
    HLE_AS("SceNpTrophy", "sceNpTrophyDestroyHandle", hle_ok),
    HLE("SceNpTrophy", sceNpTrophyGetTrophyUnlockState),
    HLE("SceNpTrophy", sceNpTrophyUnlockTrophy),
    HLE_AS("SceCommonDialog", "sceCommonDialogSetConfigParam", hle_ok),
    HLE_AS("SceCommonDialog", "sceCommonDialogUpdate", hle_ok),
    HLE_AS("SceCommonDialog", "sceNpTrophySetupDialogInit", hle_ok),
    HLE_AS("SceCommonDialog", "sceNpTrophySetupDialogGetStatus", hle_dialog_finished),
    HLE("SceCommonDialog", sceNpTrophySetupDialogGetResult),
    HLE_AS("SceCommonDialog", "sceNpTrophySetupDialogTerm", hle_ok),
    HLE_AS("SceCommonDialog", "sceNetCheckDialogInit", hle_ok),
    HLE_AS("SceCommonDialog", "sceNetCheckDialogGetStatus", hle_dialog_finished),
    HLE("SceCommonDialog", sceNetCheckDialogGetResult),
    HLE_AS("SceCommonDialog", "sceNetCheckDialogTerm", hle_ok),
    HLE("SceCommonDialog", sceImeDialogInit),
    HLE("SceCommonDialog", sceImeDialogGetStatus),
    HLE("SceCommonDialog", sceImeDialogGetResult),
    HLE("SceCommonDialog", sceImeDialogTerm),
    HLE_AS("SceCommonDialog", "sceImeDialogAbort", hle_sceImeDialogTerm),
    HLE_AS("SceAppUtil", "sceAppUtilInit", hle_ok),
    HLE_AS("SceAppUtil", "sceAppUtilShutdown", hle_ok),
    HLE("SceAppUtil", sceAppUtilSystemParamGetInt),
    HLE("SceAppUtil", sceAppUtilSystemParamGetString),
    HLE("SceAppUtil", sceAppUtilReceiveAppEvent),
};
const unsigned hle_net_count = sizeof(hle_net_table) / sizeof(hle_net_table[0]);
