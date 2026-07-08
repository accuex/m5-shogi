// キャラクター定義 — 編集はこのファイルだけで OK。
//
// SD 上のファイル (stem から自動生成):
//   /cards/{stem}.png / .jpg / .react.wav / .wav
//   成り面: /cards/{stem}.nari.png 等
//
// CHAR(      stem, 英名, 日名, 成り英名, 成り日名, UID 7バイト…, 成りトグル, 成り必須)
// CHAR_TOGGLE(stem, 英名, 日名, UID 7バイト…)  … #10 NULL 専用

CHAR("01", "KING RABBIT", "キングラビット", "FAKE TANUKI", "王(ネタ)", 0x04, 0x54, 0x3E, 0x82, 0x7E,
     0x24, 0x91, false, true)
CHAR("02", "JEWEL RABBIT", "ジュエルラビット", "ERROR KAPPA", "玉(ネタ)", 0x04, 0x54, 0x3F, 0x82,
     0x7E, 0x24, 0x91, false, true)
CHAR("03", "ROOK FALCON", "ルークファルコン", "DRAGON ROOK", "龍", 0x04, 0x54, 0x47, 0x82, 0x7E, 0x24,
     0x91, false, true)
CHAR("04", "BISHOP OWL", "ビショップオウル", "ARCANE HORSE", "馬", 0x04, 0x54, 0x46, 0x82, 0x7E,
     0x24, 0x91, false, true)
CHAR("05", "GOLD LION", "ゴールドライオン", "GOLD SLIME", "金(ネタ)", 0x04, 0x54, 0x45, 0x82, 0x7E,
     0x24, 0x91, false, true)
CHAR("06", "SILVER FOX", "シルバーフォックス", "GILDED FOX", "成銀", 0x04, 0x54, 0x44, 0x82, 0x7E,
     0x24, 0x91, false, true)
CHAR("07", "KNIGHT STAG", "ナイトスタッグ", "GILDED STAG", "成桂", 0x04, 0x54, 0x43, 0x82, 0x7E,
     0x24, 0x91, false, true)
CHAR("08", "LANCE WOLF", "ランスウルフ", "GILDED WOLF", "成香", 0x04, 0x54, 0x42, 0x82, 0x7E, 0x24,
     0x91, false, true)
CHAR("09", "PAWN MOUSE", "ポーンマウス", "GOLDEN MOUSE", "と金", 0x04, 0x54, 0x41, 0x82, 0x7E, 0x24,
     0x91, false, true)
CHAR_TOGGLE("10", "NULL", "NULL駒", 0x04, 0x54, 0x40, 0x82, 0x7E, 0x24, 0x91)
