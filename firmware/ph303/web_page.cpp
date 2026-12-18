// The web page (served by web.cpp). Plain HTML + JS, no libraries.
#include "config.h"
#if WEB_ENABLED
extern const char WEB_PAGE[];
const char WEB_PAGE[] = R"HTML(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>pH-303</title>
<style>
:root{--bg:#16171a;--panel:#212329;--line:#33363e;--text:#e8e8ea;--dim:#8a8d96;--or:#ff9a1f;--red:#ff3b30;--blue:#2f7dff;--a:#2bd94a;--b:#d040ff}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--text);font:14px/1.35 system-ui,sans-serif}
header{position:sticky;top:0;z-index:5;display:flex;flex-wrap:wrap;gap:8px;align-items:center;padding:8px 12px;background:#0e0f11;border-bottom:1px solid var(--line)}
h1{margin:0 8px 0 0;line-height:0}h1 svg{height:46px;fill:var(--text)}h1 .liq{fill:var(--a)}
header a{color:var(--dim);margin-left:auto}header a:hover{color:var(--text)}
h2{font-size:13px;text-transform:uppercase;letter-spacing:1px;color:var(--dim);margin:0 0 8px}
main{display:grid;gap:12px;padding:12px;max-width:1100px;margin:auto}
details{background:var(--panel);border:1px solid var(--line);border-radius:8px;padding:0 12px;min-width:0}
details[open]{padding-bottom:10px}
summary{display:flex;align-items:center;gap:8px;padding:11px 0;cursor:pointer;list-style:none;user-select:none}
summary::-webkit-details-marker{display:none}
summary::before{content:"";width:7px;height:7px;margin:0 4px 0 2px;border:solid var(--dim);border-width:0 2px 2px 0;transform:rotate(-45deg);transition:transform .15s}
details[open]>summary::before{transform:rotate(45deg)}
summary:hover h2{color:var(--text)}summary h2{margin:0}
button,select,input{background:#2c2f37;color:var(--text);border:1px solid var(--line);border-radius:5px;padding:6px 10px;font:inherit}
button{cursor:pointer}button:hover{border-color:#555}button:disabled{opacity:.4;cursor:default}
button.on{background:var(--or);color:#000;border-color:var(--or)}
#play.on{background:var(--red);border-color:var(--red);color:#fff}
.va.on{background:var(--a);border-color:var(--a);color:#000}.vb.on{background:var(--b);border-color:var(--b);color:#000}
#dot{width:9px;height:9px;border-radius:50%;background:#555}#dot.ok{background:var(--a)}
.tools{display:flex;flex-wrap:wrap;gap:6px;align-items:center;margin-bottom:8px}
.tools .t{color:var(--dim);margin-left:6px}
.muted{color:var(--dim);font-size:12px}
@keyframes bl{50%{background:#fff;color:#000}}
#songs{max-height:240px;overflow-y:auto;border:1px solid var(--line);border-radius:6px;margin-bottom:8px}
.song{display:flex;gap:10px;padding:5px 8px;cursor:pointer;border-bottom:1px solid #2a2c33}
.song:hover{background:#2a2c33}.song.sel{outline:2px solid #fff;outline-offset:-2px}
.song .n{color:var(--dim);width:28px;text-align:right}
.song.cur{background:var(--or);color:#000}.song.cur .n{color:#000}
.song.q{animation:bl .5s steps(2) infinite}
.song .tag{margin-left:auto;font-size:11px}
.parts{display:grid;grid-template-columns:repeat(8,1fr);gap:4px}
.pb{padding:6px 0;text-align:center}
.pb small{display:block;font-size:10px;color:var(--dim)}
.pb.cur{background:var(--or);color:#000;border-color:var(--or)}.pb.cur small{color:#000}
.pb.edit{outline:2px solid #fff;outline-offset:-2px}
.pb.pend{animation:bl .25s steps(2) infinite}
.pb.empty{opacity:.45}
.bars{display:flex;gap:3px;flex-wrap:wrap}
.bars button{min-width:34px;padding:4px 0}
.bars button.play{box-shadow:inset 0 -3px 0 var(--red)}
#roll{display:grid;grid-template-columns:34px repeat(16,1fr);gap:1px;background:var(--line);border:1px solid var(--line);user-select:none;touch-action:manipulation}
#roll div{background:#1b1c20;height:15px;font-size:10px;color:var(--dim);display:flex;align-items:center;justify-content:center}
#roll .k{justify-content:flex-start;padding-left:3px;background:#24262c}
#roll .bk{background:#17181b}#roll .k.bk{background:#101113}
#roll .c{border-top:1px solid #3a3d46}
#roll .n{background:var(--or)!important}
#roll .n.ac{background:var(--red)!important}
#roll .tie{background:#a65f00!important}
#roll .ph{box-shadow:inset 0 0 0 9px rgba(255,255,255,.14)}
#roll .row{height:22px;cursor:pointer;color:var(--text);font-size:11px}
#roll .row.k{color:var(--dim);font-size:10px}
#roll .row.ya{background:var(--red)!important}#roll .row.ys{background:var(--blue)!important}#roll .row.yt{background:#a65f00!important}
#roll .beat{border-left:1px solid #50535c}
.sl{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:8px 16px}
.sl label{display:block;font-size:12px;color:var(--dim)}
.sl label b{float:right;color:var(--text);font-weight:500}
input[type=range]{width:100%;accent-color:var(--or);padding:0}
</style></head><body>
<header>
 <h1><svg viewBox="0 0 2165 768" role="img" aria-label="pH-303"><g transform="translate(0,768) scale(.05,-.05)"><path d="M4145 15338 c-70 -20 -152 -51 -190 -71 -11 -6 -37 -20 -58 -31 -137 -73 -283 -228 -350 -371 -16 -33 -33 -68 -38 -78 -58 -110 -76 -393 -35 -557 52 -208
184 -411 330 -509 22 -14 51 -34 65 -43 14 -10 60 -34 101 -54 41 -21 78 -42 83 -48 4 -6 6 -819 5 -1806 l-3 -1795 -28 -80 c-28 -81 -50 -128 -124 -265
-70 -131 -154 -284 -163 -300 -16 -26 -87 -153 -118 -210 -16 -30 -40 -73 -52 -95 -38 -67 -93 -167 -118 -215 -12 -25 -32 -61 -44 -80 -11 -19 -34 -60 -51
-90 -16 -30 -37 -66 -45 -80 -9 -14 -32 -54 -50 -90 -64 -120 -104 -195 -128 -235 -13 -22 -31 -53 -39 -70 -8 -16 -26 -48 -40 -70 -13 -22 -36 -62 -49 -90
-14 -27 -36 -66 -48 -85 -12 -19 -36 -62 -53 -95 -18 -33 -44 -80 -58 -105 -14 -25 -42 -76 -61 -115 -20 -38 -55 -101 -77 -140 -22 -38 -49 -88 -59 -110
-11 -22 -38 -71 -60 -110 -23 -38 -48 -83 -56 -100 -8 -16 -26 -48 -39 -70 -23 -38 -41 -71 -85 -152 -11 -21 -25 -45 -30 -53 -22 -36 -163 -287 -212 -380
-10 -19 -29 -53 -41 -75 -27 -46 -92 -164 -119 -215 -10 -19 -30 -53 -43 -75 -13 -22 -27 -47 -31 -55 -9 -19 -122 -220 -135 -240 -5 -8 -18 -33 -29 -55
-11 -22 -32 -60 -46 -85 -29 -51 -117 -213 -151 -280 -13 -25 -28 -52 -33 -60 -27 -45 -126 -223 -190 -345 -58 -109 -99 -184 -140 -255 -21 -36 -52 -92
-69 -125 -18 -33 -42 -78 -54 -100 -13 -22 -36 -65 -52 -95 -16 -30 -55 -101 -87 -157 -32 -56 -58 -104 -58 -107 0 -2 -16 -33 -36 -68 -20 -34 -55 -99 -79
-143 -23 -44 -57 -107 -75 -140 -18 -33 -54 -100 -80 -150 -25 -49 -74 -137 -107 -195 -59 -102 -79 -138 -169 -305 -40 -73 -157 -309 -190 -380 -26 -58
-77 -216 -95 -295 -6 -25 -20 -83 -32 -130 -25 -100 -31 -547 -10 -650 7 -30 19 -89 27 -130 25 -124 68 -245 140 -401 14 -31 26 -59 26 -62 0 -3 18 -38 41
-79 233 -417 590 -736 999 -894 36 -14 86 -34 112 -45 26 -10 55 -19 66 -19 11 0 39 -7 63 -15 47 -17 187 -42 316 -56 48 -5 1805 -8 4315 -6 3995 2 4238 3
4313 20 198 43 262 61 300 81 17 9 34 16 39 16 27 0 219 90 339 159 382 218 726 641 875 1076 148 432 148 888 0 1320 -31 91 -140 322 -219 465 -17 30 -53
98 -81 150 -61 115 -124 231 -154 285 -13 22 -40 74 -62 115 -72 139 -139 265 -169 320 -17 30 -45 82 -63 115 -31 57 -141 254 -160 285 -25 42 -148 257
-154 270 -4 8 -18 33 -31 55 -13 22 -33 56 -43 75 -28 51 -130 244 -175 330 -21 41 -59 111 -83 155 -24 44 -53 98 -64 120 -11 22 -31 58 -43 80 -13 22 -45
81 -72 130 -26 50 -56 102 -66 117 -11 14 -19 29 -19 33 0 3 -17 37 -39 73 -21 37 -53 93 -70 125 -17 31 -45 83 -62 115 -18 31 -45 82 -61 112 -16 30 -49
91 -74 135 -24 44 -47 87 -51 95 -4 8 -41 76 -83 150 -42 74 -80 142 -84 150 -4 8 -18 33 -31 55 -13 22 -33 56 -43 75 -10 19 -28 52 -40 73 -44 75 -66 113
-100 177 -19 36 -38 70 -42 75 -4 6 -24 42 -45 80 -21 39 -48 88 -60 110 -12 22 -45 85 -75 140 -29 55 -56 105 -60 110 -4 6 -24 42 -44 80 -20 39 -41 77
-46 85 -15 25 -126 224 -134 240 -4 8 -18 33 -31 55 -14 22 -34 58 -45 80 -11 22 -30 56 -41 75 -24 38 -58 101 -125 225 -23 44 -54 100 -68 125 -14 25 -33
59 -41 77 -8 17 -28 55 -45 83 -17 28 -45 79 -64 113 -100 185 -169 309 -186 337 -6 8 -18 31 -28 50 -10 19 -34 62 -52 95 -75 133 -92 166 -166 315 -92
187 -96 196 -125 290 l-24 75 -3 1760 c-2 968 0 1770 3 1782 5 23 73 73 97 73 21 0 160 94 221 150 413 378 377 1058 -74 1383 -13 9 -39 28 -58 42 -19 14
-40 25 -47 25 -6 0 -17 6 -23 14 -14 16 -103 50 -220 82 l-86 24 -1820 -1 c-1786 -1 -1821 -2 -1890 -21z m3650 -608 c118 -14 184 -57 234 -156 31 -60 32
-193 2 -252 -67 -130 -134 -164 -341 -169 -188 -5 -227 -16 -259 -73 l-22 -39 3 -1993 c4 -2171 2 -2087 59 -2276 10 -34 19 -67 19 -74 0 -6 9 -29 19 -52
10 -23 38 -86 62 -141 23 -55 46 -104 50 -110 3 -5 35 -64 69 -130 92 -175 112 -211 221 -402 54 -95 99 -176 99 -179 0 -4 6 -15 14 -23 7 -9 30 -47 51 -86
62 -117 106 -198 133 -245 13 -25 40 -74 60 -110 19 -36 46 -85 60 -110 13 -25 40 -73 58 -107 19 -34 48 -86 65 -115 17 -29 36 -62 41 -73 5 -11 20 -38 33
-60 14 -22 31 -54 39 -70 8 -17 38 -71 66 -120 60 -104 110 -194 156 -283 18 -35 37 -69 42 -75 5 -7 31 -52 57 -102 26 -49 65 -120 86 -157 21 -36 39 -69
39 -71 0 -6 112 -209 130 -237 6 -8 16 -26 22 -40 12 -25 160 -291 178 -320 5 -8 26 -46 46 -85 20 -38 46 -88 58 -110 27 -47 80 -143 112 -204 13 -24 28
-49 33 -55 5 -6 41 -74 81 -151 40 -77 76 -144 80 -150 7 -9 45 -78 102 -185 10 -19 36 -66 58 -105 21 -38 52 -95 68 -125 43 -81 86 -160 112 -205 13 -22
39 -69 58 -105 20 -36 57 -101 83 -145 26 -44 64 -111 84 -150 20 -38 54 -101 75 -140 22 -38 49 -88 60 -110 11 -22 31 -58 43 -80 31 -52 147 -267 204
-375 25 -47 50 -90 55 -97 5 -6 24 -40 42 -75 43 -83 99 -185 134 -245 16 -26 43 -77 61 -113 18 -36 40 -78 49 -95 9 -16 42 -75 72 -130 30 -55 62 -114 71
-130 273 -495 341 -780 276 -1150 -24 -138 -104 -345 -179 -465 -12 -19 -29 -47 -38 -63 -158 -280 -583 -559 -914 -598 -94 -11 -8388 -15 -8506 -4 -465 44
-859 351 -1109 865 -4 8 -19 56 -34 105 -126 437 -73 749 214 1263 15 26 41 74 59 107 18 33 42 78 54 100 37 64 86 154 131 240 23 44 68 124 99 177 31 54
56 101 56 105 0 3 6 14 14 22 7 9 31 48 51 86 21 39 55 102 76 140 61 111 74 136 116 215 22 41 55 102 73 135 67 122 154 282 197 365 25 47 57 105 71 130
13 25 40 74 60 110 19 36 38 70 42 75 4 6 23 39 42 75 20 36 46 83 58 105 23 41 65 117 104 190 12 22 29 51 38 65 16 25 58 99 98 173 11 20 29 54 40 75 12
20 38 69 59 107 21 39 48 88 61 110 13 22 32 56 42 75 10 19 30 53 43 75 14 22 32 54 40 70 8 17 28 54 45 83 59 103 90 158 126 227 20 39 40 75 44 80 4 6
24 40 44 78 20 37 52 97 72 135 20 37 40 72 44 77 7 9 51 89 102 185 10 19 30 55 44 80 14 25 46 83 71 130 25 47 62 114 83 150 21 36 52 91 69 123 17 31
45 83 62 115 17 31 49 87 70 124 22 36 39 69 39 73 0 5 107 198 131 235 5 8 14 26 21 40 7 14 17 32 24 40 6 8 35 60 64 115 29 55 56 105 60 110 4 6 24 40
44 78 77 144 107 198 136 247 17 28 37 66 45 83 8 18 23 44 32 59 10 15 42 69 71 120 29 51 57 100 62 108 5 8 24 44 42 80 17 36 52 101 77 145 90 158 220
417 232 460 4 17 22 68 39 115 28 77 42 148 70 340 6 39 9 871 10 2044 0 1968 0 1979 -20 2011 -30 49 -75 62 -215 64 -192 2 -268 24 -332 93 -103 113 -99
317 8 414 57 50 67 56 127 69 74 17 3397 21 3537 5z"/>
<path class="liq" d="M3960 7151 c-107 -22 -125 -48 -405 -586 -43 -82 -124 -231 -180 -330 -56 -99 -115 -202 -129 -230 -15 -27 -46 -84 -70 -125 -23 -41 -98 -176 -165 -300
-178 -325 -215 -392 -456 -830 -148 -268 -147 -267 -147 -329 0 -89 35 -147 111 -186 77 -39 900 -49 971 -11 73 39 84 58 270 480 268 609 249 574 352 625
131 66 281 23 342 -97 32 -63 236 -673 236 -705 0 -23 56 -146 78 -170 66 -74 207 -78 286 -8 28 25 55 83 71 158 9 38 22 88 30 113 8 25 24 81 35 125 12
44 29 109 39 145 27 91 57 201 81 295 37 140 61 228 81 295 11 36 19 72 19 80 0 15 22 98 60 230 10 36 28 103 40 150 61 241 120 410 156 450 84 93 237 104
355 25 44 -29 92 -135 115 -253 8 -42 23 -120 34 -172 11 -52 27 -133 36 -180 8 -47 21 -107 29 -135 7 -27 16 -72 20 -100 3 -27 10 -64 16 -81 5 -17 16
-68 24 -115 18 -105 40 -212 100 -504 26 -126 53 -262 60 -301 8 -39 18 -89 23 -110 6 -22 13 -61 17 -89 3 -27 10 -64 16 -81 5 -17 16 -67 23 -110 54 -307
67 -356 112 -395 84 -74 238 -66 302 15 25 32 54 108 81 216 29 112 58 220 81 300 10 36 28 101 40 145 27 99 57 202 80 280 16 53 28 93 72 245 43 143 126
212 254 211 161 -1 206 -54 307 -358 42 -126 97 -286 123 -358 25 -71 52 -150 60 -175 52 -173 79 -223 142 -258 90 -50 195 -24 272 68 67 80 29 74 595 80
474 5 513 6 545 24 78 41 112 98 112 187 0 63 -13 92 -187 404 -200 360 -276 497 -315 570 -23 44 -71 132 -105 195 -34 63 -109 201 -165 305 -56 105 -162
296 -235 425 -133 237 -306 552 -378 690 -48 91 -61 106 -112 134 l-40 21 -2090 1 c-1149 1 -2106 -1 -2125 -5z M5759 4440 c-110 -19 -142 -68 -209 -325
-25 -96 -56 -210 -77 -285 -9 -30 -19 -71 -24 -90 -4 -19 -30 -125 -59 -235 -29 -110 -54 -211 -57 -225 -3 -14 -13 -52 -23 -85 -9 -33 -27 -96 -39 -140
-68 -248 -85 -288 -143 -351 -86 -94 -255 -99 -346 -11 -58 55 -83 110 -148 322 -15 50 -35 113 -45 140 -10 28 -28 84 -40 125 -12 41 -30 100 -40 130 -9
30 -52 161 -94 292 -99 309 -129 349 -259 349 -102 0 -142 -32 -209 -167 -29 -58 -60 -104 -87 -128 -84 -76 -17 -70 -975 -76 -855 -5 -860 -5 -900 -26 -65
-35 -55 -20 -272 -419 -69 -126 -160 -291 -203 -365 -303 -533 -329 -594 -350 -797 -43 -416 256 -812 662 -878 118 -19 8305 -24 8443 -5 416 57 718 478
665 926 -19 154 -58 239 -433 929 -65 121 -151 280 -191 353 -101 190 -124 223 -176 252 l-45 25 -610 0 c-605 0 -610 0 -650 -22 -70 -37 -129 -123 -326
-480 -105 -189 -139 -225 -246 -254 -69 -19 -113 -16 -187 15 -72 30 -129 129 -212 374 -86 252 -123 294 -255 294 -106 0 -169 -53 -207 -175 -18 -58 -30
-99 -83 -294 -12 -43 -29 -105 -39 -138 -22 -71 -51 -179 -80 -290 -12 -44 -29 -109 -40 -145 -10 -36 -28 -99 -40 -140 -11 -41 -27 -95 -36 -120 -18 -56
-52 -172 -64 -225 -44 -189 -97 -273 -195 -314 -91 -38 -124 -39 -200 -2 -96 45 -140 114 -169 261 -15 73 -35 166 -76 353 -11 50 -27 130 -36 177 -8 47
-20 102 -25 123 -6 22 -17 76 -25 120 -8 45 -23 125 -33 177 -35 173 -59 294 -81 405 -49 250 -63 322 -120 610 -11 55 -30 149 -41 210 -37 198 -110 269
-250 245z"/></g>
<g transform="translate(645,767.5) scale(.05,-.05)"><path d="M5447 6883 c-13 -13 -8 -5418 5 -5431 18 -18 1293 -17 1305 1 4 6 8 490 8 1075 0 934 2 1064 15 1072 9 6 490 9 1275 7 l1260 -2 3 -1074 c2 -845 5 -1077 15
-1083 23 -15 1283 -10 1296 6 8 10 10 728 9 2722 l-3 2709 -655 0 -655 0 -3 -1057 c-2 -836 -5 -1058 -15 -1059 -147 -6 -2525 5 -2532 12 -6 7 -11 373 -13
1047 -2 570 -5 1043 -7 1050 -5 13 -1295 19 -1308 5z M14382 6873 c-14 -27 -5 -1142 9 -1159 9 -11 271 -14 1532 -16 l1522 -3 80 -31 c148 -57 185 -87 237
-192 l33 -67 0 -180 c0 -176 -1 -181 -28 -238 -34 -73 -115 -154 -187 -189 -124 -60 -87 -58 -1285 -58 -719 0 -1103 -3 -1115 -10 -18 -10 -19 -31 -19 -548
-1 -295 2 -542 7 -549 5 -9 288 -12 1152 -15 l1145 -4 72 -26 c221 -81 308 -224 301 -494 -5 -220 -67 -334 -223 -411 -112 -55 -78 -54 -1708 -56 -1463 -2
-1509 -3 -1522 -21 -17 -23 -22 -1120 -5 -1146 8 -13 198 -15 1587 -18 1595 -3 1834 1 1953 33 30 8 66 15 80 15 28 0 268 77 345 110 116 50 184 89 295 167
136 96 275 257 355 408 47 91 125 332 125 387 0 16 8 61 18 101 42 174 20 686 -38 872 -10 33 -21 73 -25 88 -12 55 -77 176 -137 254 -85 112 -292 277 -370
297 -54 13 -37 46 55 106 158 105 286 247 356 395 18 39 36 77 41 86 91 173 116 869 39 1103 -10 33 -19 66 -19 74 0 33 -113 260 -175 351 -144 212 -400
396 -683 490 -56 19 -193 52 -362 88 -132 28 -3424 33 -3438 6z M21360 6883 c-147 -7 -428 -58 -520 -93 -25 -10 -58 -21 -75 -24 -38 -9 -245 -110 -310
-152 -167 -107 -348 -294 -439 -454 -20 -36 -41 -72 -46 -80 -13 -21 -78 -165 -94 -209 -62 -165 -75 -231 -107 -532 -19 -182 -7 -2352 15 -2489 122 -791
628 -1292 1406 -1391 133 -16 951 -24 961 -8 14 23 12 1152 -3 1167 -9 9 -84 12 -272 12 -274 1 -428 15 -481 44 -16 9 -34 16 -38 16 -11 0 -66 39 -105 75
-62 56 -118 156 -149 265 -17 61 -18 127 -18 1115 l0 1050 23 84 c50 179 135 289 275 359 107 53 179 62 508 62 177 0 248 3 257 12 9 9 12 152 12 583 0 431
-3 574 -12 583 -11 11 -602 15 -788 5z M22618 6884 c-14 -14 -10 -1160 5 -1172 7 -5 132 -12 302 -15 311 -5 360 -13 486 -77 58 -30 162 -137 194 -200 75
-149 76 -171 73 -1313 -3 -1001 -3 -1013 -25 -1087 -42 -148 -131 -260 -256 -323 -123 -63 -167 -70 -481 -74 -182 -2 -284 -7 -293 -15 -22 -18 -19 -1154 3
-1162 24 -9 672 -6 814 3 138 10 275 34 361 62 31 11 65 19 75 19 10 1 37 9 59 20 22 11 46 19 52 20 27 0 262 114 318 153 22 15 56 38 76 51 78 52 224 198
313 312 51 66 146 232 146 257 1 7 9 30 20 52 11 22 19 44 20 50 0 5 9 32 19 60 27 72 57 185 78 300 17 93 18 181 18 1315 l0 1215 -23 158 c-13 87 -30 173
-38 192 -8 19 -14 45 -14 57 0 103 -188 464 -316 608 -90 100 -236 223 -325 274 -59 34 -204 106 -212 106 -5 0 -23 7 -40 15 -18 8 -54 21 -82 29 -27 7 -63
19 -80 24 -53 19 -187 50 -295 68 -112 18 -937 34 -952 18z M25607 6884 c-10 -10 -9 -1156 1 -1171 6 -9 354 -13 1537 -15 l1530 -3 68 -28 c168 -68 242
-151 271 -306 51 -267 -24 -472 -204 -561 -123 -60 -100 -59 -1300 -60 -602 0 -1100 -4 -1107 -8 -17 -11 -26 -1074 -10 -1096 11 -14 141 -16 1147 -20
l1135 -5 75 -25 c180 -59 255 -132 300 -291 77 -269 -16 -541 -210 -614 -147 -56 -107 -55 -1726 -52 -1290 2 -1492 1 -1502 -12 -9 -11 -12 -154 -10 -593
l3 -579 1675 0 1675 0 160 28 c87 16 166 32 175 36 8 5 33 12 54 15 106 20 344 129 478 222 263 179 400 383 512 759 101 340 63 907 -81 1220 -73 159 -290
371 -460 449 -45 21 -44 50 5 76 131 71 253 182 326 295 21 33 47 72 57 87 11 15 19 31 19 35 0 4 7 22 16 38 23 44 52 139 69 225 8 41 20 98 27 125 7 32
12 153 12 340 1 302 -13 417 -69 549 -7 17 -23 58 -36 91 -94 248 -281 474 -484 586 -169 93 -330 159 -460 189 -346 80 -190 74 -2021 78 -902 1 -1643 -1
-1647 -4z M1550 5680 c-126 -9 -280 -28 -335 -42 -22 -5 -69 -16 -104 -24 -57 -13 -107 -29 -246 -81 -22 -8 -47 -20 -55 -27 -8 -6 -40 -25 -70 -40 -353
-180 -602 -535 -690 -986 -47 -241 -45 -124 -43 -2365 1 -1986 2 -2090 19 -2102 29 -21 1237 -19 1254 2 10 12 12 429 9 2053 -4 1938 -3 2041 14 2112 48
201 165 316 369 364 108 26 1309 23 1423 -3 145 -33 240 -97 322 -218 13 -19 23 -38 23 -44 0 -5 10 -29 22 -52 22 -42 22 -47 26 -603 5 -631 2 -664 -56
-783 -41 -83 -132 -184 -192 -213 -130 -61 -129 -61 -828 -66 l-642 -4 -5 -21 c-3 -12 -4 -263 -3 -557 l3 -535 680 -3 c701 -3 921 4 1085 33 485 87 866
355 1061 744 56 113 112 274 136 396 7 39 18 93 24 120 33 161 18 1520 -20 1720 -67 358 -247 671 -506 879 -51 42 -96 76 -99 76 -2 0 -31 17 -63 38 -123
79 -260 133 -449 177 -227 52 -317 57 -1164 60 -437 2 -842 0 -900 -5z M11346 4544 c-19 -18 -25 -1087 -7 -1099 19 -11 2480 -10 2491 1 11 11 15 1087 4
1105 -11 18 -2471 11 -2488 -7z"/></g></svg></h1>
 <button id="play">RUN</button>
 <button class="va" data-v="0">A</button><button class="vb" data-v="1">B</button>
 <span id="status" class="muted"></span>
 <a href="https://github.com/JediMongoose/pH-303" target="_blank" rel="noopener">GitHub</a>
 <div id="dot" title="connection"></div>
</header>
<main>
<details id="s-songs" open><summary><h2>Songs <span class="muted" id="sinfo"></span></h2></summary>
 <div id="songs"></div>
 <div class="tools"><button id="sload">Load</button><button id="sren">Rename</button><button id="scopy">Copy</button>
 <button id="sdel">Delete</button><button id="snew">New song</button></div>
 <p class="muted">Pick a song, then Load: while playing it starts when the playing part's loop ends. New, Copy and Delete write to flash, so they need the pH-303 stopped.</p>
</details>
<details id="s-parts" open><summary><h2>Parts of <span id="pname"></span></h2></summary>
 <div class="parts" id="parts"></div>
 <p class="muted">Click a part to edit it and play it (while playing it starts when the playing part's loop ends), as the white keys.</p>
</details>
<details id="s-edit" open><summary><h2>Edit <span id="ename"></span></h2></summary>
 <div class="tools"><span class="t">Length</span><select id="len"></select>
  <span class="t">Bar</span><span class="bars" id="bars"></span>
  <label class="muted"><input type="checkbox" id="follow"> follow</label></div>
 <div class="tools">
  <button id="odn">Oct &minus;</button><button id="oup">Oct +</button>
  <button id="rl">&#9664;</button><button id="rr">&#9654;</button>
  <button id="cpb">Copy bar</button><button id="psb">Paste bar</button><button id="clb">Clear bar</button>
  <button id="cpp">Copy part</button><button id="psp">Paste part</button>
 </div>
 <div id="roll"></div>
 <p class="muted">Click a cell to place a note (again to remove it); A/B at the top picks the voice. TIE holds the note before it; ACC and SLIDE go on notes. Copy part, load another song, Paste part: that copies parts between songs. Edits play at once and are saved on the pH-303 2 s after it stops.</p>
</details>
<details id="s-sound" open><summary><h2>Sound <span id="sname"></span></h2></summary><div class="sl" id="vsl"></div>
 <h2 style="margin-top:14px">Master</h2><div class="sl" id="gsl"></div>
 <p class="muted">Saved with the song (but VOLUME and A/B MIX are the player's).</p></details>
<details id="s-backup"><summary><h2>Backup</h2></summary>
 <div class="tools"><a href="/api/backup" download="pH-303 songs.bin"><button>Download all songs</button></a>
 <button id="rest">Restore from a backup...</button><input type="file" id="rfile" accept=".bin" style="display:none">
 <button id="save">Save now</button><button id="fact">Factory songs 1-8</button></div>
 <p class="muted" id="binfo">The backup is one file with every song (the edited ones as they are now). Restoring replaces all songs on the pH-303 with the backup's. Restore and the factory songs need the pH-303 stopped.</p>
</details>
<details id="s-wifi"><summary><h2>Wi-Fi</h2></summary>
 <p id="wstat" class="muted"></p>
 <div class="tools"><button id="wscan">Scan</button><select id="wlist" style="min-width:180px"><option value="">(scan for networks)</option></select></div>
 <div class="tools"><input id="wssid" placeholder="network name" style="min-width:180px">
 <input id="wpass" type="password" placeholder="password" style="min-width:160px">
 <button id="wjoin">Join</button><button id="wforget">Use own network</button></div>
 <p class="muted">If the network can't be joined within 20 s, the pH-303 makes its own network again (ph303, password 12345678), and this page opens by itself when you join it.</p>
</details>
</main>
<script>
const $=s=>document.querySelector(s),NB=8,NS=16;
const NN=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'];
const nn=n=>NN[n%12]+(Math.floor(n/12)-1),num2=n=>String(n+1).padStart(2,'0');
let st=null,ev=0,ep=0,eb=0,part=null,base=36,gen=-1,myGen=-1,lg=-1,dirtyP=0,songs=[],sel=-1,clipBar=null,clipPart=null;
async function req(u,body){const r=await fetch(u,body?{method:'POST',body}:{});const t=await r.text();
 if(r.status==409){alert(t);throw t}if(!r.ok)throw t;return t}
const post=(u,o)=>req(u,new URLSearchParams(o));
const cmd=(c,n)=>post('/api/cmd',n==null?{c}:{c,n});

// ---------- songs
function loadSongs(){req('/api/songs').then(t=>{const j=JSON.parse(t);songs=j.songs;lg=j.lg;drawSongs()})}
function drawSongs(){const S=$('#songs');S.innerHTML='';
 songs.forEach(([n,name])=>{const d=document.createElement('div');d.className='song';d.dataset.n=n;
  d.innerHTML='<span class="n">'+num2(n)+'</span><span></span><span class="tag"></span>';d.children[1].textContent=name;
  d.onclick=()=>{sel=n;drawSongState()};d.ondblclick=()=>{sel=n;cmd('load',n)};S.appendChild(d)});
 drawSongState()}
function drawSongState(){if(!st)return;document.querySelectorAll('.song').forEach(d=>{const n=+d.dataset.n;
 d.classList.toggle('cur',n==st.sn);d.classList.toggle('q',n==st.q);d.classList.toggle('sel',n==sel);
 d.querySelector('.tag').textContent=n==st.sn?(st.dirty?'playing, not saved yet':'playing'):n==st.q?'queued':''});
 $('#sinfo').textContent=songs.length+' songs'}
const selName=()=>{const s=songs.find(x=>x[0]==sel);return s?s[1]:''};
$('#sload').onclick=()=>{if(sel>=0)cmd('load',sel)};
$('#sren').onclick=()=>{if(sel<0)return;const s=prompt('Name (up to 16 characters):',selName());if(s&&s.trim())post('/api/name',{n:sel,s:s.trim().slice(0,16)}).then(loadSongs)};
$('#scopy').onclick=()=>{if(sel>=0)cmd('copy',sel).then(n=>{sel=+n;loadSongs()})};
$('#sdel').onclick=()=>{if(sel>=0&&confirm('Delete song '+num2(sel)+' '+selName()+'? This can\'t be undone (unless it is in a backup).'))cmd('del',sel).then(()=>{sel=-1;loadSongs()})};
$('#snew').onclick=()=>cmd('new').then(n=>{sel=+n;loadSongs()});

// ---------- parts
const P=$('#parts');for(let i=0;i<8;i++){const b=document.createElement('button');b.className='pb';b.dataset.p=i;
 b.innerHTML='P'+(i+1)+'<small></small>';b.onclick=()=>{ep=i;eb=0;if(st&&st.bars[i])cmd('part',i);loadPart()};P.appendChild(b)}
function drawParts(){if(!st)return;$('#pname').textContent=num2(st.sn)+' '+st.nm;
 document.querySelectorAll('.pb').forEach(b=>{const p=+b.dataset.p,n=st.bars[p];b.querySelector('small').textContent=n?n+' bar'+(n>1?'s':''):'empty';
  b.classList.toggle('cur',p==st.cp);b.classList.toggle('pend',p==st.pp);b.classList.toggle('edit',p==ep);b.classList.toggle('empty',!n)})}

// ---------- part editor: part.steps[bar][voice][step] = {n, k (0 rest, 1 note, 2 tie), a, s}
function parsePart(t){const [sn,bars,d]=t.trim().split(' ');const steps=[];let o=0;
 for(let b=0;b<NB;b++){steps.push([]);for(let v=0;v<2;v++){const row=[];for(let i=0;i<NS;i++,o+=4){const f=parseInt(d.substr(o+2,2),16);
  row.push({n:parseInt(d.substr(o,2),16),k:f&3,a:(f>>2)&1,s:(f>>3)&1})}steps[b].push(row)}}
 return {sn:+sn,bars:+bars,steps}}
function partData(){const hx=v=>v.toString(16).padStart(2,'0');let d='';
 part.steps.forEach(bar=>bar.forEach(row=>row.forEach(s=>{d+=hx(s.n)+hx(s.k|(s.a<<2)|(s.s<<3))})));return d}
function loadPart(){const p=ep;req('/api/part?p='+p).then(t=>{if(p!=ep)return;part=parsePart(t);dirtyP=0;
 if(eb>=Math.max(1,part.bars))eb=0;fitOctave();drawEditor();drawParts()})}
function fitOctave(){const ns=part.steps[eb][ev].filter(s=>s.k==1).map(s=>s.n);if(ns.length){const lo=Math.min(...ns);base=Math.max(12,Math.min(84,lo-lo%12))}}
function savePart(){dirtyP=1;clearTimeout(savePart.t);savePart.t=setTimeout(()=>{const o={p:ep,b:part.bars,sn:part.sn,d:partData()};
 post('/api/part',o).then(g=>{myGen=+g;dirtyP=0}).catch(()=>{dirtyP=0;loadPart()})},150)}
const L=$('#len');L.add(new Option('empty',0));for(let i=1;i<=NB;i++)L.add(new Option(i+' bar'+(i>1?'s':''),i));
L.onchange=()=>{const old=part.bars,nb=+L.value;
 for(let b=old;b<nb;b++)if(old>0&&part.steps[b].every(r=>r.every(s=>s.k==0)))part.steps[b]=JSON.parse(JSON.stringify(part.steps[b%old]));
 part.bars=nb;if(eb>=Math.max(1,nb))eb=0;drawEditor();savePart()};
function drawBars(){const B=$('#bars');B.innerHTML='';for(let b=0;b<Math.max(1,part.bars);b++){const x=document.createElement('button');
 x.textContent=b+1;x.className=(b==eb?'on':'');x.onclick=()=>{eb=b;fitOctave();drawEditor()};B.appendChild(x)}drawBarPlay()}
function drawBarPlay(){document.querySelectorAll('#bars button').forEach((x,b)=>x.classList.toggle('play',!!(st&&st.pl&&st.cp==ep&&st.br==b)))}
// the note a TIE at (bar, i) holds: back through the loop to the last note (a rest ends it)
function heldNote(b,i){const nb=Math.max(1,part.bars);for(let k=0;k<nb*NS;k++){if(--i<0){i=NS-1;b=(b-1+nb)%nb}
 const s=part.steps[b][ev][i];if(s.k==1)return s.n;if(s.k==0)return null}return null}
const R=$('#roll');
function cell(cls,txt,fn){const d=document.createElement('div');d.className=cls;if(txt!=null)d.textContent=txt;if(fn)d.onclick=fn;R.appendChild(d);return d}
function drawEditor(){if(!part)return;drawBars();L.value=part.bars;drawRoll()}
function drawRoll(){if(!part)return;R.innerHTML='';const row=part.steps[eb][ev];
 $('#ename').textContent='part '+(ep+1)+' · voice '+'AB'[ev]+' · bar '+(eb+1)+(part.bars?'':' (empty part)');
 const ph=st&&st.pl&&st.cp==ep&&st.br==eb?st.st:-1;
 for(let n=base+24;n>=base;n--){const bk=[1,3,6,8,10].includes(n%12);
  cell('k'+(bk?' bk':'')+(n%12==0?' c':''),n%12==0||n==base+24?nn(n):'');
  for(let i=0;i<NS;i++){const s=row[i];let c=(bk?'bk':'')+(n%12==0?' c':'')+(i%4==0?' beat':'');
   if(s.k==1&&s.n==n)c+=' n'+(s.a?' ac':'');
   if(s.k==2&&heldNote(eb,i)==n)c+=' tie';
   if(i==ph)c+=' ph';
   cell(c,null,()=>{if(s.k==1&&s.n==n)s.k=0;else{s.k=1;s.n=n;post('/api/cmd',{c:'prev',n,a:s.a,v:ev}).catch(()=>{})}drawRoll();savePart()})}}
 [['TIE','t'],['ACC','a'],['SLIDE','s']].forEach(([lab,key])=>{cell('row k',lab);
  for(let i=0;i<NS;i++){const s=row[i],on=key=='t'?s.k==2:(s.k==1&&s[key]);
   cell('row'+(i%4==0?' beat':'')+(on?' y'+key:'')+(i==ph?' ph':''),key=='t'?(i+1):'',()=>{
    if(key=='t')s.k=s.k==2?0:2;else if(s.k==1)s[key]^=1;drawRoll();savePart()})}})}
$('#oup').onclick=()=>{base=Math.min(96,base+12);drawRoll()};$('#odn').onclick=()=>{base=Math.max(0,base-12);drawRoll()};
const rot=d=>{const r=part.steps[eb][ev];part.steps[eb][ev]=d>0?[r[15],...r.slice(0,15)]:[...r.slice(1),r[0]];drawRoll();savePart()};
$('#rl').onclick=()=>rot(-1);$('#rr').onclick=()=>rot(1);
$('#cpb').onclick=()=>{clipBar=JSON.stringify(part.steps[eb][ev])};
$('#psb').onclick=()=>{if(clipBar){part.steps[eb][ev]=JSON.parse(clipBar);drawRoll();savePart()}};
$('#clb').onclick=()=>{if(!confirm('Clear bar '+(eb+1)+' of voice '+'AB'[ev]+'?'))return;part.steps[eb][ev].forEach(s=>{s.k=0;s.a=0;s.s=0});drawRoll();savePart()};
$('#cpp').onclick=()=>{clipPart=JSON.stringify({bars:part.bars,steps:part.steps});$('#psp').textContent='Paste part ('+(st?st.nm:'')+' P'+(ep+1)+')'};
$('#psp').onclick=()=>{if(!clipPart)return;if(!confirm('Replace part '+(ep+1)+' (both voices, every bar) with the copied part?'))return;
 const c=JSON.parse(clipPart);part.bars=c.bars;part.steps=c.steps;eb=0;fitOctave();drawEditor();savePart()};

// ---------- sound
const VP=[['Cut off',0],['Resonance',1],['Env mod',2],['Decay',3],['Accent',4],['Tuning',6],['Sub osc',9],['Drive',7],['Delay send',8],['Wave',5]];
const GP=[['Tempo',10],['Volume',11],['A/B mix',12],['Delay time',13],['Feedback',14],['Reverb',15]];
const DT=['1/16','1/8T','1/8','1/8.','1/4','1/4.'];
function fmt(p,x){if(p==10)return Math.round(60+x*140)+' BPM';if(p==13)return DT[Math.min(5,Math.floor(x*6))];
 if(p==5)return x<.5?'saw':'square';if(p==6){const c=Math.round((x-.5)*200);return(c>0?'+':'')+c+' cents'}
 if(p==12)return x<.01?'A':x>.99?'B':Math.abs(x-.5)<.005?'A+B':Math.round(x*127);return Math.round(x*127)}
const sliders={};let busy=null;
function mk(el,[name,p]){const l=document.createElement('label');l.innerHTML=name+' <b></b>';const r=document.createElement('input');
 r.type='range';r.min=0;r.max=1;r.step=p==5?1:p==13?1/6:0.005;l.appendChild(r);el.appendChild(l);sliders[p]={r,b:l.querySelector('b')};
 r.oninput=()=>{let x=+r.value;if(p==13)x=Math.min(5,Math.floor(x*6))/6+1/12;if(p==10)x=(Math.round(60+x*140)-60)/140;
  sliders[p].b.textContent=fmt(p,x);busy=p;sendP(p,x)};r.onchange=()=>{busy=null}}
let pq={},pt=null;
function sendP(p,x){pq[p]=x;if(pt)return;pt=setTimeout(()=>{const e=Object.entries(pq);pq={};pt=null;
 e.forEach(([p,x])=>post('/api/prm',{v:ev,p,x:x.toFixed(4)}).catch(()=>{}))},40)}
VP.forEach(d=>mk($('#vsl'),d));GP.forEach(d=>mk($('#gsl'),d));
function drawSliders(){if(!st)return;$('#sname').textContent='voice '+'AB'[ev];
 for(const p in sliders){if(+p==busy)continue;const x=p<10?st.vp[ev][p]:st.gp[p-10];sliders[p].r.value=x;sliders[p].b.textContent=fmt(+p,x)}}

// ---------- backup
$('#rest').onclick=()=>$('#rfile').click();
$('#rfile').onchange=()=>{const f=$('#rfile').files[0];$('#rfile').value='';if(!f)return;
 if(!confirm('Replace ALL songs on the pH-303 with the ones in "'+f.name+'"?'))return;
 const fd=new FormData();fd.append('f',f,f.name);$('#binfo').textContent='Restoring...';
 req('/api/restore',fd).then(n=>{$('#binfo').textContent='Restored '+n+' songs.';loadSongs();loadPart()}).catch(e=>{$('#binfo').textContent='Restore failed: '+e})};
$('#save').onclick=()=>cmd('save').then(()=>$('#binfo').textContent='Saved.');
$('#fact').onclick=()=>{if(confirm('Write the factory songs 1-8 again? Songs 1-8 as they are now are lost.'))cmd('factory').then(()=>{loadSongs();loadPart()})};

// ---------- sections: click a heading to fold it (this browser remembers)
document.querySelectorAll('details').forEach(d=>{const k='ph303.'+d.id;
 try{const v=localStorage.getItem(k);if(v!=null)d.open=v=='1'}catch(e){}
 d.ontoggle=()=>{try{localStorage.setItem(k,d.open?'1':'0')}catch(e){}}});

// ---------- header + polling
$('#play').onclick=()=>cmd('play');
document.querySelectorAll('[data-v]').forEach(b=>b.onclick=()=>{ev=+b.dataset.v;cmd('voice',ev);if(part){fitOctave();drawRoll()}drawSliders();drawVoice()});
const drawVoice=()=>document.querySelectorAll('[data-v]').forEach(b=>b.classList.toggle('on',+b.dataset.v==ev));
let first=1,lastPh='';
function poll(){req('/api/state').then(t=>{const old=st;st=JSON.parse(t);$('#dot').className='ok';
 if(first){first=0;ev=st.ev;ep=st.cp;loadPart();loadSongs();sel=st.sn}
 if(st.ev!=ev){ev=st.ev;if(part){fitOctave();drawRoll()}}
 if(part&&st.sn!=part.sn&&!dirtyP){ep=st.cp;eb=0;loadPart()}
 if(st.gen!=gen){if(gen>=0&&st.gen!=myGen&&!dirtyP)loadPart();gen=st.gen}
 if(st.lg!=lg||(old&&old.nm!=st.nm))loadSongs();
 if($('#follow').checked&&st.pl&&part){if(ep!=st.cp){ep=st.cp;loadPart()}else if(eb!=st.br&&st.br>=0){eb=st.br;drawEditor()}}
 $('#play').classList.toggle('on',!!st.pl);$('#play').textContent=st.pl?'STOP':'RUN';drawVoice();
 $('#status').textContent=num2(st.sn)+' '+st.nm+' · P'+(st.cp+1)+(st.pp>=0?' > P'+(st.pp+1):'')+(st.q>=0?' · next song '+num2(st.q):'')+
  ' · '+Math.round(st.bpm)+' BPM'+(st.ext?' (MIDI clock)':'')+(st.fs?'':' · NO FILE SYSTEM: nothing is saved');
 drawParts();drawSongState();drawSliders();
 const ph=st.pl+','+st.cp+','+st.br+','+st.st;if(ph!=lastPh){lastPh=ph;drawBarPlay();if(part)drawRoll()}
}).catch(()=>{$('#dot').className=''}).finally(()=>setTimeout(poll,st&&st.pl?120:400))}
poll();

// ---------- Wi-Fi
const esc=t=>t.replace(/[&<>"]/g,c=>'&#'+c.charCodeAt(0)+';');
function wifiStat(){req('/api/wifi').then(t=>{const w=JSON.parse(t);$('#wstat').innerHTML=
 w.mode=='sta'?'Joined <b>'+esc(w.ssid)+'</b>: open <b>http://'+w.host+'/</b> or http://'+w.ip+'/':
 w.mode=='joining'?'Joining <b>'+esc(w.ssid)+'</b>...':
 'Own network <b>'+esc(w.ap)+'</b> at http://'+w.ip+'/'+(w.ssid?' (could not join <b>'+esc(w.ssid)+'</b>)':'');
 if(!$('#wssid').value&&w.ssid)$('#wssid').value=w.ssid}).catch(()=>{})}
wifiStat();setInterval(wifiStat,5000);
function scan(fresh){req('/api/scan'+(fresh?'?new=1':'')).then(t=>{if(t=='busy'){$('#wscan').textContent='Scanning...';setTimeout(()=>scan(0),1000);return}
 $('#wscan').textContent='Scan';const l=JSON.parse(t).sort((a,b)=>b[1]-a[1]),W=$('#wlist');W.innerHTML='<option value="">'+l.length+' networks</option>';
 l.forEach(([n,r,lk])=>W.add(new Option(n+'  ('+r+' dBm'+(lk?'':', open')+')',n)))})}
$('#wscan').onclick=()=>scan(1);
$('#wlist').onchange=()=>{if($('#wlist').value){$('#wssid').value=$('#wlist').value;$('#wpass').focus()}};
$('#wjoin').onclick=()=>{const s=$('#wssid').value.trim(),p=$('#wpass').value;
 if(!s)return alert('Enter a network name');if(p&&p.length<8)return alert('Wi-Fi passwords are at least 8 characters');
 if(!confirm('Join "'+s+'"? This page will disconnect. If it works, reconnect your device to "'+s+'" and open http://ph303.local/ - otherwise rejoin pH-303.'))return;
 post('/api/wifi',{s,p}).then(()=>{$('#wstat').textContent='Joining '+s+'...'})};
$('#wforget').onclick=()=>{if(!confirm('Forget the saved network and use the pH-303\'s own network?'))return;post('/api/wifi',{s:''})};
</script></body></html>
)HTML";
#endif
