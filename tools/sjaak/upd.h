/* upd.h - the update that must not be disturbed.  It looks dead serious, and there is no update. */
static void upd_screen(void)
{
    int i, bad = upfl > 0; char b[40]; u32 wh = C(0xf2f4f6), gy = C(0x9aa6b2); float a; full = 1; rect(0, 0, W, 200, bad ? C(0x3a0a0c) : C(0x0e141c), 1);
    for (i = 0; i < 40; i++) { float u = i / 40.f; a = i * .15708f - 1.5708f; disc(38 + cs(a) * 22, 42 + sn(a) * 22, 2.2f, u * 100 < uprog ? (bad ? RED : C(0x4aa8ff)) : C(0x2a3644), 1); } sprintf(b, "%d%%", (int)uprog); tc(0, 38, 32, b, wh);
    tx(0, 74, 14, "Systeemupdate 4.1.0", wh); tx(2, 74, 36, bad ? "FOUT: INVOER ONTVANGEN" : "STAP 3 VAN 7", bad ? C(0xff8078) : gy); { static const char *S[] = { "KERNEL VERVANGEN", "GEHEUGEN HERSCHRIJVEN", "SECTOREN CONTROLEREN", "BOOTLOADER BIJWERKEN" }; tx(2, 74, 48, S[(int)(T * .4f) & 3], gy); } sprintf(b, "SECTOR %05d / 88412", 30000 + (int)(T * 211) % 50000); tx(2, 74, 60, b, gy);
    { int on = bad || ((int)(T * 1.6f) & 1); rect(10, 82, 220, 74, on ? C(0xf0b020) : C(0xc88a10), 1); for (i = 0; i < 16; i++) { tri(10 + i * 15, 82, 18 + i * 15, 82, 11 + i * 15, 89, C(0x141414), i < 15); tri(10 + i * 15, 156, 18 + i * 15, 156, 17 + i * 15, 149, C(0x141414), i < 15); }
      tri(40, 94, 18, 142, 62, 142, C(0x141414), 1); tri(40, 101, 24, 138, 56, 138, on ? C(0xffd040) : C(0xe0a020), 1); rect(38, 112, 4, 13, C(0x141414), 1); rect(38, 129, 4, 4, C(0x141414), 1); tx(0, 72, 92, "WAARSCHUWING", C(0x141414)); tx(0, 72, 109, "RAAK GEEN KNOP AAN", C(0x141414)); tx(2, 72, 130, "KANS OP BLIJVENDE SCHADE", C(0x141414)); }
    rect(10, 166, 220, 6, C(0x2a3644), 1); rect(10, 166, 2.2f * uprog, 6, bad ? RED : C(0x4aa8ff), 1); if (uphit) { sprintf(b, "SCHADE: %d ONDERDELEN", uphit * 1277); tx(2, 10, 180, b, C(0xff8078)); } else tx(2, 10, 180, "ZET HET APPARAAT NIET UIT", gy);
}
