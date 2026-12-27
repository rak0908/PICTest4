// ブロック崩し基板 (BlockBreaker 34x54mm) 用のケースとゴムボタン
//
// 部品 (part で切り替え、STLは印刷する向きで出力する)
//   "front"  表ケース   (PLA/PETG)  OLEDの窓・ボタン穴・ICSP用スリット
//   "back"   裏ケース   (PLA/PETG)  ネジ穴・ブザーの音穴
//   "keypad" ボタンシート (TPU)      左右のボタンを薄い膜でつないだ1枚もの。膜の裏に導電パッドを貼る
//   "spacer" スペーサー枠 (PLA/PETG)  基板とボタンシートの間に入れ、導電パッドと接点の隙間を作る
//   "door"   電池フタ   (PLA/PETG)  上側のつめで引っかけ、M2ネジ1本で留める
//   "assembly" 組み立て確認用 (印刷しない)
//
// 組み立て: 裏ケース → 基板 → スペーサー枠 → ボタンシート → 表ケース の順に重ね、
//           裏側から M2 x 10mm のタッピングネジ4本で留める。
//           電池フタは上側のつめを裏ケースの内側に引っかけ、下側中央を M2 x 4mm のタッピングネジ1本で留める (6mm だと先端が基板裏の C5 に届く)。
//
// 座標: X = 基板の左端から右へ、Y = 基板の下端から上へ (表から見た向き)、
//       Z = 0 が基板の裏面、Z = BOARD_T が基板の表面。

part = "assembly";

$fn = 48;

// ---- 基板 ----
BOARD_W = 34;
BOARD_H = 54;
BOARD_T = 1.6;
BOARD_R = 2;
HOLE_INSET = 2.6;
HOLES = [for (y = [HOLE_INSET, BOARD_H - HOLE_INSET], x = [HOLE_INSET, BOARD_W - HOLE_INSET]) [x, y]]; // 基板座標 (左上原点、下向き)

// ---- ケース共通 ----
FIT = 0.3;          // 基板とケース内壁の隙間
WALL = 1.5;         // 側面の厚さ
PLATE = 1.5;        // 天面・底面の厚さ
BOSS_D = 4.4;       // ネジ受けの太さ
PILOT_D = 1.7;      // 表ケース側の下穴 (M2タッピング)
PILOT_ROOF_DEPTH = 0.6; // 下穴を天面に食い込ませる深さ (天面の厚さより小さくする)
SCREW_D = 2.4;      // 裏ケース側の通し穴
HEAD_D = 4.2;       // ネジ頭の座ぐり径
HEAD_DEPTH = 1.2;   // ネジ頭の座ぐり深さ

// ---- 表側の高さ ----
FRONT_SPACE = 5.6;  // 基板表面から天面裏までの高さ (OLEDモジュールの高さ + 余裕)

// OLEDの表示窓 (基板座標)。実物に合わせて調整する
WIN_CX = 16.0;
WIN_CY = 18.9;
WIN_W = 12.0;       // 横 (表示の短辺方向)
WIN_H = 24.0;       // 縦 (表示の長辺方向)
WIN_CHAMFER = 1.0;  // 窓の外側の面取り

// ICSP書き込み用スリット (ピンヘッダを押し当てる)
ICSP_X0 = 9.3;
ICSP_X1 = 24.7;
ICSP_Y = BOARD_H - 3.5;
ICSP_SLIT = 2.8;

// ---- 裏側の高さ ----
BACK_SPACE = 4.6;   // 基板裏面から底面裏までの高さ (電池ホルダー 4.1mm + 余裕)
BACK_PLATE = 2.0;   // 裏ケースの底の厚さ (電池フタをはめ込むため表ケースより厚い)
BUZZER_X = 28.0;    // ブザーの中心 (基板座標)
BUZZER_Y = 38.0;
SOUND_HOLE_D = 1.5;

// ---- 電池フタ (基板座標) ----
BAT_OPEN = [5.0, 5.2, 25.6, 30.2]; // 底の開口 [x0, y0, x1, y1]。CR2032 (直径20mm) が通る大きさ
DOOR_LEDGE = 1.5;   // 開口の周りでフタを受ける幅 (左右と上)
DOOR_BOTTOM_Y = 34.2; // フタの下端 (ネジを通すため下側は広く取る)
DOOR_R = 2.0;       // フタの角の丸み
DOOR_T = 1.2;       // フタの厚さ (底の表面とそろう)
DOOR_FIT = 0.2;     // フタとくぼみの隙間
DOOR_SCREWS = [[15.3, 32.6]]; // フタのネジ位置 (下側中央に1本)
DOOR_BOSS_TOP = -1.4; // フタ用ネジ受けの上端の高さ (基板裏の小さな部品に当たらない高さ)
TONGUE_X0 = 9.0;    // フタ上側のつめの範囲
TONGUE_X1 = 21.6;
TONGUE_LEN = 1.3;   // つめが開口の縁から奥へ入り込む長さ
TONGUE_T = 0.8;     // つめの厚さ

// ---- ボタン ----
KEY_INSET = 8.5;
KEYS = [[KEY_INSET, 40.0], [BOARD_W - KEY_INSET, 40.0]]; // 接点の中心 (基板座標)
KEY_D = 7.0;        // 押しボタンの直径
KEY_HOLE_D = 7.6;   // 表ケースのボタン穴
KEY_PROTRUDE = 1.5; // 表ケースからの飛び出し量
PILL_D = 5.0;       // 導電パッドの直径 (購入したものに合わせる)
PILL_T = 0.8;       // 導電パッドの厚さ (購入したものに合わせる)
PILL_GAP = 0.6;     // 導電パッドと接点の隙間 (押し込む量)
MEMBRANE_T = 0.8;   // ボタンシートの膜の厚さ

// ボタンシートとスペーサー枠の範囲 (基板座標)
KP_X0 = 1.2;
KP_X1 = 32.8;
KP_Y0 = 33.6;
KP_Y1 = 46.4;
KP_BAND = 1.2;      // 縁の押さえ幅

PILL_RECESS = 0.2;  // パッドの接着面が膜の下面から奥に入る深さ
assert(PILL_RECESS > 0 && PILL_RECESS < MEMBRANE_T && PILL_RECESS < PILL_T && PILL_GAP > 0,
       "導電パッド、くぼみ、膜厚、隙間の指定を確認してください");
SPACER_T = PILL_T - PILL_RECESS + PILL_GAP;              // スペーサー枠の厚さ
KP_Z = BOARD_T + SPACER_T;                 // ボタンシートの下面の高さ
ROOF_Z = BOARD_T + FRONT_SPACE;            // 天面の裏の高さ
TOP_Z = ROOF_Z + PLATE;                    // 表ケースの一番上
KEY_TOP_Z = TOP_Z + KEY_PROTRUDE;          // ボタンの頂上
BOTTOM_Z = -BACK_SPACE - BACK_PLATE;       // 裏ケースの一番下

// 基板座標 (上が0) をケース座標 (下が0) に変換
function bx(p) = p[0];
function by(p) = BOARD_H - p[1];

module rounded_rect(w, h, r, grow = 0) {
    offset(r = r + grow) offset(delta = -r) square([w, h]);
}

module board_outline(grow = 0) {
    rounded_rect(BOARD_W, BOARD_H, BOARD_R, grow);
}

// 基板座標の矩形 (上が0) を描く
module board_rect(x0, y0, x1, y1) {
    translate([x0, BOARD_H - y1]) square([x1 - x0, y1 - y0]);
}

module band(x0, y0, x1, y1, w) {
    difference() {
        board_rect(x0, y0, x1, y1);
        board_rect(x0 + w, y0 + w, x1 - w, y1 - w);
    }
}

// ---------------------------------------------------------------- 表ケース
module front_cover() {
    difference() {
        union() {
            // 側面と天面
            difference() {
                linear_extrude(TOP_Z) board_outline(FIT + WALL);
                translate([0, 0, -1]) linear_extrude(ROOF_Z + 1) board_outline(FIT);
            }
            // ネジ受け (基板の表面に当たる)
            for (h = HOLES)
                translate([bx(h), by(h), BOARD_T]) cylinder(d = BOSS_D, h = TOP_Z - BOARD_T);
            // ボタンシートの縁を押さえるリブ
            translate([0, 0, KP_Z + MEMBRANE_T])
                linear_extrude(ROOF_Z - (KP_Z + MEMBRANE_T) + 0.01) band(KP_X0, KP_Y0, KP_X1, KP_Y1, KP_BAND);
        }
        // ネジの下穴 (天面は貫通させない)
        for (h = HOLES)
            translate([bx(h), by(h), BOARD_T - 1]) cylinder(d = PILOT_D, h = ROOF_Z + PILOT_ROOF_DEPTH - (BOARD_T - 1));
        // OLEDの窓 (外側を面取り)
        translate([WIN_CX, BOARD_H - WIN_CY, ROOF_Z - 0.01])
            hull() {
                translate([-WIN_W / 2, -WIN_H / 2, 0]) cube([WIN_W, WIN_H, 0.01]);
                translate([-WIN_W / 2 - WIN_CHAMFER, -WIN_H / 2 - WIN_CHAMFER, PLATE + 0.02])
                    cube([WIN_W + WIN_CHAMFER * 2, WIN_H + WIN_CHAMFER * 2, 0.01]);
            }
        // ボタン穴
        for (k = KEYS)
            translate([bx(k), by(k), ROOF_Z - 1]) cylinder(d = KEY_HOLE_D, h = PLATE + 2);
        // ICSPスリット
        translate([0, 0, ROOF_Z - 1])
            linear_extrude(PLATE + 2) board_rect(ICSP_X0, ICSP_Y - ICSP_SLIT / 2, ICSP_X1, ICSP_Y + ICSP_SLIT / 2);
    }
}

// ---------------------------------------------------------------- 裏ケース
module back_cover() {
    difference() {
        union() {
            difference() {
                translate([0, 0, BOTTOM_Z]) linear_extrude(-BOTTOM_Z) board_outline(FIT + WALL);
                translate([0, 0, -BACK_SPACE]) linear_extrude(BACK_SPACE + 1) board_outline(FIT);
            }
            // ネジ受け (基板の裏面に当たる)
            for (h = HOLES)
                translate([bx(h), by(h), -BACK_SPACE - 0.01]) cylinder(d = BOSS_D, h = BACK_SPACE + 0.01);
            // 電池フタ用のネジ受け
            for (d = DOOR_SCREWS)
                translate([bx(d), by(d), -BACK_SPACE - 0.01]) cylinder(d = BOSS_D, h = DOOR_BOSS_TOP + BACK_SPACE);
        }
        // 電池フタの開口とはめ込み用のくぼみ
        translate([0, 0, BOTTOM_Z - 1]) linear_extrude(BACK_PLATE + 2) board_rect(BAT_OPEN[0], BAT_OPEN[1], BAT_OPEN[2], BAT_OPEN[3]);
        translate([0, 0, BOTTOM_Z - 1]) linear_extrude(DOOR_T + 1) door_outline(0);
        for (d = DOOR_SCREWS)
            translate([bx(d), by(d), BOTTOM_Z]) cylinder(d = PILOT_D, h = DOOR_BOSS_TOP - BOTTOM_Z - 0.6);
        for (h = HOLES) {
            translate([bx(h), by(h), BOTTOM_Z - 1]) cylinder(d = SCREW_D, h = -BOTTOM_Z + 2);
            translate([bx(h), by(h), BOTTOM_Z - 1]) cylinder(d = HEAD_D, h = HEAD_DEPTH + 1);
        }
        // ブザーの音穴
        for (d = [[0, 0], [2.5, 0], [-2.5, 0], [0, 2.5], [0, -2.5]])
            translate([BUZZER_X + d[0], BOARD_H - BUZZER_Y + d[1], BOTTOM_Z - 1])
                cylinder(d = SOUND_HOLE_D, h = BACK_PLATE + 2);
    }
}

// ---------------------------------------------------------------- 電池フタ
// フタの外形 (角を丸めた矩形)。shrink でくぼみより小さくする
module door_outline(shrink) {
    x0 = BAT_OPEN[0] - DOOR_LEDGE + shrink;
    x1 = BAT_OPEN[2] + DOOR_LEDGE - shrink;
    y0 = BAT_OPEN[1] - DOOR_LEDGE + shrink;
    y1 = DOOR_BOTTOM_Y - shrink;
    translate([x0, BOARD_H - y1]) rounded_rect(x1 - x0, y1 - y0, DOOR_R - shrink);
}

// ケースの外側の面を Z=0 として作る (この向きのまま印刷できる)
module battery_door() {
    ledge = BACK_PLATE - DOOR_T;
    difference() {
        union() {
            linear_extrude(DOOR_T) door_outline(DOOR_FIT);
            // 上側のつめ: 開口の縁の内側に引っかける
            translate([0, 0, DOOR_T - 0.01])
                linear_extrude(ledge + 0.01) board_rect(TONGUE_X0, BAT_OPEN[1] + DOOR_FIT, TONGUE_X1, BAT_OPEN[1] + DOOR_FIT + 0.8);
            translate([0, 0, BACK_PLATE])
                linear_extrude(TONGUE_T) board_rect(TONGUE_X0, BAT_OPEN[1] - TONGUE_LEN, TONGUE_X1, BAT_OPEN[1] + DOOR_FIT + 0.8);
        }
        for (d = DOOR_SCREWS)
            translate([bx(d), by(d), -1]) cylinder(d = SCREW_D, h = DOOR_T + 2);
    }
}

// ---------------------------------------------------------------- ボタンシート (TPU)
// 膜の下面を Z=0 として作る (この向きのまま印刷できる)
module keypad() {
    difference() {
        union() {
            linear_extrude(MEMBRANE_T) board_rect(KP_X0, KP_Y0, KP_X1, KP_Y1);
            for (k = KEYS)
                translate([bx(k), by(k), 0]) cylinder(d = KEY_D, h = KEY_TOP_Z - KP_Z);
        }
        // 導電パッドを貼る位置の目印 (浅いくぼみ)
        for (k = KEYS)
            translate([bx(k), by(k), -0.01]) cylinder(d = PILL_D + 0.3, h = PILL_RECESS + 0.01);
    }
}

// ---------------------------------------------------------------- スペーサー枠
module spacer() {
    linear_extrude(SPACER_T) band(KP_X0, KP_Y0, KP_X1, KP_Y1, KP_BAND);
}

// ---------------------------------------------------------------- 組み立て確認用
module board_dummy() {
    color("darkgreen") difference() {
        linear_extrude(BOARD_T) board_outline();
        for (h = HOLES) translate([bx(h), by(h), -1]) cylinder(d = 2.2, h = 4);
    }
}

if (part == "front") {
    // 天面を下にして印刷する
    translate([0, 0, TOP_Z]) mirror([0, 0, 1]) front_cover();
} else if (part == "back") {
    translate([0, 0, -BOTTOM_Z]) back_cover();
} else if (part == "keypad") {
    keypad();
} else if (part == "spacer") {
    spacer();
} else if (part == "door") {
    battery_door();
} else if (part == "assembly") {
    board_dummy();
    color("gray", 0.5) front_cover();
    color("gray", 0.8) back_cover();
    color("orange") translate([0, 0, BOARD_T]) spacer();
    color("black") translate([0, 0, KP_Z]) keypad();
    color("white") translate([0, 0, BOTTOM_Z]) battery_door();
} else {
    assert(false, str("不明な部品名: ", part));
}
