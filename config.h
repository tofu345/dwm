/* See LICENSE file for copyright and license details. */

#include <X11/XF86keysym.h>
#include "exitdwm.c"
#include "movestack.c"

/* appearance */
static const unsigned int borderpx  = 1;        /* border pixel of windows */
static const unsigned int snap      = 32;       /* snap pixel */
static const unsigned int systraypinning = 0;   /* 0: sloppy systray follows selected monitor, >0: pin systray to monitor X */
static const unsigned int systrayonleft  = 0;   /* 0: systray in the right corner, >0: systray on left of status text */
static const unsigned int systrayspacing = 3;   /* systray spacing */
static const int systraypinningfailfirst = 1;   /* 1: if pinning fails, display systray on the first monitor, 0: display systray on the last monitor */
static const int showsystray        = 1;        /* 0 means no systray */
static const int showbar            = 1;        /* 0 means no bar */
static const int topbar             = 1;        /* 0 means bottom bar */
static const int horizpadbar        = 0;        /* horizontal padding for statusbar */
static const int vertpadbar         = 12;       /* vertical padding for statusbar */
static const int focusonwheel       = 0;        /* 0 allows the user to scroll window without changing focus */

static const char font[]            = "CaskaydiaMono Nerd Font:style=Bold:size=9";
static const char *fonts[]          = { font };

/* https://github.com/tonybanters/dwm/blob/master/config.h */
static const char col_bg[]          = "#101010";  // background
static const char col_fg[]          = "#99a0c2";  // foreground
static const char col_sel[]         = "#c9d3ff";  // foreground selected
static const char col_blk[]         = "#000000";  // black

static const char *colors[][3] = {
    /*                      fg         bg         border (cannot be empty) */
    [SchemeNorm]        = { col_fg,    col_blk,   "#101014" }, // Unselected windows
    [SchemeSel]         = { col_sel,   col_blk,   "#353743" }, // Selected window
    [SchemeStatus]      = { col_fg,    col_blk,   col_blk   }, // Statusbar right
    [SchemeTagsSel]     = { col_sel,   col_blk,   col_blk   }, // Tagbar left selected
    [SchemeTagsNorm]    = { col_fg,    col_blk,   col_blk   }, // Tagbar left unselected
    [SchemeInfoSel]     = { col_fg,    col_blk,   col_blk   }, // infobar middle selected
    [SchemeInfoNorm]    = { col_fg,    col_blk,   col_blk   }, // infobar middle unselected
};

/* tagging */
static const char *tags[]    = { "", "", "󰈙", "󰝚", "󰺵", "6", "7", "8", "9" };
static const char *tagsalt[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9" };
static const int momentaryalttags = 0; /* 1 means alttags will show only when key is held down */

static const unsigned int ulinepad      = 5;    /* horizontal padding between the underline and tag */
static const unsigned int ulinestroke   = 1;    /* thickness / height of the underline */
static const unsigned int ulinevoffset  = 0;    /* how far above the bottom of the bar the line should appear */
static const int ulineall               = 0;    /* 1 to show underline on all tags, 0 for just the active ones */

static const Rule rules[] = {
    /* xprop(1):
     *  WM_CLASS(STRING) = instance, class
     *  WM_NAME(STRING) = title
     */
    /* class            instance    title       tags mask     iscentered    isfloating  monitor */
    { "Gcr-prompter",   NULL,       NULL,       0,            1,            1,          -1 },
    { "Nemo",           NULL,       NULL,       0,            1,            1,          -1 },
};

/* layout(s) */
static const float mfact     = 0.5;  /* factor of master area size [0.05..0.95] */
static const int nmaster     = 1;    /* number of clients in master area */
static const int resizehints = 0;    /* 1 means respect size hints in tiled resizals */
static const int lockfullscreen = 1; /* 1 will force focus on the fullscreen window */
static const int refreshrate = 60;   /* refresh rate (per second) for client move/resize */
static const int decorhints  = 1;    /* 1 means respect decoration hints */

static const Layout layouts[] = {
    /* symbol   arrange function */
    { "[]=",    tile }, /* first entry is default */
    { "[M]",    monocle },
    { "[D]",    deck },
    { "><>",    NULL }, /* no layout function means floating behavior */
    { NULL,     NULL },
};

/* key definitions */
#define MODKEY Mod4Mask
#define TAGKEYS(KEY,TAG) \
    { MODKEY,                       KEY,      view,             {.ui = 1 << TAG} }, \
    { MODKEY|ControlMask,           KEY,      toggleview,       {.ui = 1 << TAG} }, \
    { MODKEY|ShiftMask,             KEY,      tag,              {.ui = 1 << TAG} }, \
    { MODKEY|ControlMask|ShiftMask, KEY,      toggletag,        {.ui = 1 << TAG} }

/* helper for spawning shell commands in the pre dwm-5.0 fashion */
#define SHCMD(cmd) { .v = (const char*[]){ "/bin/sh", "-c", cmd, NULL } }

/* commands */
static char        dmenumon[2]  = "0"; /* component of dmenucmd, manipulated in spawn() */
static const char *dmenucmd[]   = { "dmenu_run", "-m", dmenumon, "-fn", font, "-nb", col_blk, "-nf", col_fg, "-sb", col_blk, "-sf", col_sel, NULL };
static const char *termcmd[]    = { "alacritty", NULL };
static const char *rofi[]       = { "rofi", "-modi", "drun,run", "-show", "drun", NULL };
static const char *browser[]    = { "librewolf", NULL };
static const char *power_mode[] = { "dwm-power-mode", NULL };
static const char *screenshot[] = { "dwm-screenshot", NULL };
static const char *audio_play[] = { "dwm-audio-play", NULL };
static const char *nemo[]       = { "nemo", NULL };

static const Key keys[] = {
    /* modifier           keycodes  function        argument */
    { MODKEY,           XK_Return,  spawn,          {.v = termcmd } },
    { MODKEY,                XK_r,  spawn,          {.v = dmenucmd } },
    { MODKEY,                XK_d,  spawn,          {.v = rofi } },
    { MODKEY,                XK_e,  spawn,          {.v = nemo } },
    { MODKEY|ShiftMask,      XK_b,  spawn,          {.v = browser } },
    { 0,                 XK_Print,  spawn,          {.v = screenshot } },
    { MODKEY|ControlMask,    XK_p,  spawn,          {.v = power_mode} },
    { MODKEY|ShiftMask,      XK_w,  spawn,          SHCMD("alacritty -T 'wiremix' -e wiremix") },
    { MODKEY|ShiftMask,      XK_v,  spawn,          SHCMD("xsel -bc") },
    { MODKEY|ShiftMask,      XK_l,  spawn,          SHCMD("slock & sleep .5; xset dpms force off") },
    { 0,         XF86XK_AudioPlay,  spawn,          {.v = audio_play } },
    { 0,         XF86XK_AudioMute,  spawn,          SHCMD("wpctl set-mute @DEFAULT_AUDIO_SINK@ toggle && sb-upd vol" ) },
    { 0,  XF86XK_AudioLowerVolume,  spawn,          SHCMD("wpctl set-volume @DEFAULT_AUDIO_SINK@ 3%- && sb-upd vol" ) },
    { 0,  XF86XK_AudioRaiseVolume,  spawn,          SHCMD("wpctl set-volume @DEFAULT_AUDIO_SINK@ 3%+ --limit 1.0 && sb-upd vol") },
    { 0,   XF86XK_MonBrightnessUp,  spawn,          SHCMD("brightnessctl -q set +2%") },
    { 0, XF86XK_MonBrightnessDown,  spawn,          SHCMD("brightnessctl -q --min-value=100 set 2-%") },

    { MODKEY,              XK_Tab,  view,           {0} }, // previous tag
    { MODKEY,                XK_z,  zoom,           {0} },
    { MODKEY|ShiftMask,      XK_z,  oldzoom,        {0} },
    { MODKEY|ShiftMask,      XK_q,  killclient,     {0} },
    { MODKEY,                XK_t,  setlayout,      {.v = &layouts[0]} }, // tiled
    { MODKEY,                XK_m,  setlayout,      {.v = &layouts[1]} }, // monocle
    { MODKEY|ShiftMask,      XK_d,  setlayout,      {.v = &layouts[2]} }, // deck
    { MODKEY,            XK_space,  setlayout,      {.v = &layouts[3]} }, // floating
    { MODKEY,                XK_f,  togglefullscr,  {0} },
    { MODKEY|ShiftMask,  XK_space,  togglefloating, {0} },
    { MODKEY|ShiftMask,      XK_s,  togglesticky,   {0} },
    { MODKEY,                XK_b,  togglebar,      {0} },

    { MODKEY,                XK_j,  focusstack,     {.i = +1 } },
    { MODKEY,                XK_k,  focusstack,     {.i = -1 } },
    { MODKEY,                XK_p,  incnmaster,     {.i = +1 } },
    { MODKEY|ShiftMask,      XK_p,  incnmaster,     {.i = -1 } },
    { MODKEY,                XK_x,  transfer,       {0} },
    { MODKEY,                XK_h,  setmfact,       {.f = -0.05 } },
    { MODKEY,                XK_l,  setmfact,       {.f = +0.05 } },
    { MODKEY|ShiftMask,      XK_j,  setcfact,       {.f = -0.25} },
    { MODKEY|ShiftMask,      XK_k,  setcfact,       {.f = +0.25} },
    { MODKEY|ShiftMask,      XK_o,  setcfact,       {.f =  0.00} },
    { MODKEY|ControlMask,    XK_j,  movestack,      {.i = +1 } },
    { MODKEY|ControlMask,    XK_k,  movestack,      {.i = -1 } },

    { MODKEY|ControlMask|ShiftMask,
                             XK_q,  exitdwm,        {0} },

    { MODKEY,            XK_comma,  focusmon,       {.i = -1 } },
    { MODKEY,           XK_period,  focusmon,       {.i = +1 } },
    { MODKEY|ShiftMask,  XK_comma,  tagmon,         {.i = -1 } },
    { MODKEY|ShiftMask, XK_period,  tagmon,         {.i = +1 } },
    { MODKEY,                XK_n,  togglealttag,   {0} },

    { MODKEY,                XK_0,  view,           {.ui = ~0 } },
    // { MODKEY|ShiftMask,      XK_0,  tag,            {.ui = ~0 } },

    TAGKEYS(XK_1, 0),
    TAGKEYS(XK_2, 1),
    TAGKEYS(XK_3, 2),
    TAGKEYS(XK_4, 3),
    TAGKEYS(XK_5, 4),
    TAGKEYS(XK_6, 5),
    TAGKEYS(XK_7, 6),
    TAGKEYS(XK_8, 7),
    TAGKEYS(XK_9, 8),
};

/* button definitions */
/* click can be ClkTagBar, ClkLtSymbol, ClkStatusText, ClkWinTitle, ClkClientWin, or ClkRootWin */
static const Button buttons[] = {
    /* click                event mask          button          function        argument */
    { ClkTagBar,            MODKEY,             Button1,        tag,            {0} },
    { ClkTagBar,            MODKEY,             Button3,        toggletag,      {0} },
    { ClkLtSymbol,          0,                  Button1,        layoutmenu,     {0} },
    // { ClkWinTitle,          0,                  Button2,        zoom,           {0} },
    { ClkStatusText,        0,                  Button2,        spawn,          {.v = termcmd } },
    { ClkClientWin,         MODKEY,             Button1,        movemouse,      {0} },
    { ClkClientWin,         MODKEY,             Button2,        togglefloating, {0} },
    { ClkClientWin,         MODKEY|ShiftMask,   Button1,        resizemouse,    {0} },
    { ClkTagBar,            0,                  Button1,        view,           {0} },
    { ClkTagBar,            0,                  Button3,        toggleview,     {0} },
    { ClkTagBar,            MODKEY,             Button1,        tag,            {0} },
    { ClkTagBar,            MODKEY,             Button3,        toggletag,      {0} },
};

static const char layoutmenu_cmd[] = "dwm-layoutmenu";

// vim:expandtab
