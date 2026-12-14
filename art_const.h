/*
 * art_const.h - the built-in hand-made pixel art (the PIXEL art style). Each
 * picture is rows of keys, one character a pixel; '.' is nothing, and every
 * other key is one of the picture's colours. The pictures face right. Any of
 * them can be replaced by one of the same name in OCEANART.TXT on the card.
 * Included by art.c only.
 */
#ifndef ART_CONST_H
#define ART_CONST_H

#include "aquarium_const.h"

static const char     ART_CLOWN_KEYS[] = "oyOwke";
static const uint16_t ART_CLOWN_COLS[] = {
    PIX(255, 125,  25)  /* o */,
    PIX(255, 170,  70)  /* y */,
    PIX(215,  85,  10)  /* O */,
    PIX(255, 255, 255)  /* w */,
    PIX( 25,  20,  20)  /* k */,
    PIX(255, 255, 255)  /* e */
};
static const char ART_CLOWN_DATA[] =   /* 24 x 14 */
    "...........k............"
    "..........kOkkk.k......."
    ".k.......kOOkwwkOkk....."
    "kOk.....kOyykwwkykwk...."
    "kOOkk..kkyyykwwkykwwk..."
    "kOOOOkkwkoookwwkokwwkkk."
    "kOOOOOkwkoookwwkokwwkeok"
    "kOOOOOkwkoookwwkokwwkook"
    "kOOOOkkwkoookwwkokwwkoOk"
    "kOOkk.kwkoookwwkokwwkok."
    "kOk....kkOOOkwwkOkwwkk.."
    ".k.......kOOkwwkOkwk...."
    "..........kk.kk.k.k....."
    "........................";

static const char     ART_BTANG_KEYS[] = "bBdDYkwn";
static const uint16_t ART_BTANG_COLS[] = {
    PIX( 35,  95, 235)  /* b */,
    PIX( 90, 150, 250)  /* B */,
    PIX( 25,  65, 180)  /* d */,
    PIX( 20,  40, 140)  /* D */,
    PIX(255, 220,  40)  /* Y */,
    PIX( 15,  15,  35)  /* k */,
    PIX(255, 255, 255)  /* w */,
    PIX( 10,  20,  70)  /* n */
};
static const char ART_BTANG_DATA[] =   /* 26 x 16 */
    "...........nnnnnnnn......."
    ".........nnDDDDDDDDn......"
    "n.......nDDDDDDDDDDDn....."
    "Yn.....nDDDBBBBBBBBBDn...."
    "nYnn....nBBBBBBkkkkkkkn..."
    "nYYYn..nBkkkkkkkkkkkkBBn.."
    "nYYYYnnbkkkkkkbkkkbbbkwbn."
    ".nYYYYbYkkkkkbbbbbbbbkkbbn"
    ".nYYYYbYYkkkbkbbbbbbbbbbbn"
    "nYYYYnbbkkkbkbbbbbbbbbbbbn"
    "nYYYn.nbkbbbbbbbbbbbbbbbn."
    "nYnn...nbbbbbbbbbbbbbbbn.."
    "Yn......ndddddddddddddn..."
    "n........nDdddddddddnn...."
    "..........nnnnnnnnnn......"
    "..........................";

static const char     ART_YTANG_KEYS[] = "ylYwkeo";
static const uint16_t ART_YTANG_COLS[] = {
    PIX(255, 230,  30)  /* y */,
    PIX(255, 248, 150)  /* l */,
    PIX(235, 190,  15)  /* Y */,
    PIX(255, 255, 255)  /* w */,
    PIX( 20,  20,  20)  /* k */,
    PIX(255, 255, 255)  /* e */,
    PIX(150, 105,   0)  /* o */
};
static const char ART_YTANG_DATA[] =   /* 22 x 20 */
    "........oo............"
    ".......oYYoooo........"
    "......oYYYYYYYo......."
    "......oYYYYYYYYo......"
    ".....oYYYlllllYYo....."
    "o....oYlllllllllYo...."
    "Yo..oYlllllllllllo...."
    "YYo.ollllllllllkelo..."
    "YYYooyyyyyyyyyykkyooo."
    "YYYYowyyyyyyyyyyyyyyyo"
    "YYYYywyyyyyyyyyyyyyyyo"
    "YYYooyyyyyyyyyyyyyooo."
    "YYo.oyyyyyyyyyyyyyo..."
    "Yo..oyyyyyyyyyyyyyo..."
    "o....oYYYYYYYYYYYo...."
    ".....oYYYYYYYYYYo....."
    "......oYYYYYYYYo......"
    "......oYYYYYYYo......."
    ".......oYYoooo........"
    "........oo............";

static const char     ART_BUTTERFLY_KEYS[] = "wYkeo";
static const uint16_t ART_BUTTERFLY_COLS[] = {
    PIX(250, 248, 235)  /* w */,
    PIX(255, 205,  40)  /* Y */,
    PIX( 25,  25,  25)  /* k */,
    PIX(255, 255, 255)  /* e */,
    PIX(120,  90,  20)  /* o */
};
static const char ART_BUTTERFLY_DATA[] =   /* 22 x 18 */
    "......................"
    "........ooooooo......."
    ".......oYYYYYYYo......"
    "......oYYYYwYYYYo....."
    "o....oYkkwwwwwkYYo...."
    "Yo...oYkYwwwwwkkwo...."
    "YYo.oYYYYwwwwwkkwwo..."
    "YYYooYYYYwwwwwkewwoo.."
    "YYYYoYYYYwwwwwkkwwwwo."
    "YYYYYYYYYwwwwwkkwwwwwo"
    "YYYooYYYYwwwwwkkwwooo."
    "YYo.oYYYYwwwwwkkwwo..."
    "Yo..oYYYYwwwwwkkwwo..."
    "o....oYYYwwwwwkkwo...."
    "......oYYwwwwwkYo....."
    ".......oYYYwYYYo......"
    "........ooooooo......."
    "......................";

static const char     ART_PUFFER_KEYS[] = "tlTwskeo";
static const uint16_t ART_PUFFER_COLS[] = {
    PIX(205, 185, 125)  /* t */,
    PIX(235, 220, 165)  /* l */,
    PIX(170, 150,  90)  /* T */,
    PIX(250, 245, 230)  /* w */,
    PIX( 70,  55,  35)  /* s */,
    PIX( 20,  20,  20)  /* k */,
    PIX(255, 255, 255)  /* e */,
    PIX( 90,  70,  40)  /* o */
};
static const char ART_PUFFER_DATA[] =   /* 22 x 14 */
    "......................"
    "..........ooooo......."
    ".......ooolllllooo...."
    "o.....ollllsllllllo..."
    "lo...ollslllllsllkeo.."
    "ttooottttttttttttkkto."
    "tttttttttsttsttsttttto"
    "ttttttstttttttttttttTo"
    "tttottttttstttttttttto"
    "wwo.owwwwwwwwwwwwwwwo."
    "oo...owwwwwwwwwwwwwo.."
    "......owwwwwwwwwwwo..."
    ".......ooowwwwwooo...."
    "..........ooooo.......";

static const char ART_PUFFER_BIG_DATA[] =   /* 24 x 22 */
    ".............s.........."
    "..........ooooooo......."
    "........solllllllos....."
    ".......olllllllllllo...."
    "......ollllllsllllllo..."
    ".....olllslllllllllllo.."
    "....slllllllllllsllllls."
    "o...otttttttttttttketto."
    "to.ottttttttstttttkkttto"
    "ttoottttstttttttttttttto"
    "tttotttttttttttsttttttto"
    "ttsottttttttttttttttttto"
    "ttoottstttstttttttttttto"
    "to.ottttttttttttttttttto"
    "o..owwwwwwwwwwwwwwwwwwwo"
    "....owwwwwwwwwwwwwwwwwo."
    "....swwwwwwwwwwwwwwwwws."
    ".....owwwwwwwwwwwwwwwo.."
    "......owwwwwwwwwwwwwo..."
    ".......owwwwwwwwwwwo...."
    "........sowwwwwwwos....."
    "..........ooooooo.......";

static const char     ART_SEAHORSE_KEYS[] = "hHdfkeo";
static const uint16_t ART_SEAHORSE_COLS[] = {
    PIX(255, 190,  60)  /* h */,
    PIX(255, 230, 140)  /* H */,
    PIX(205, 135,  30)  /* d */,
    PIX(255, 240, 200)  /* f */,
    PIX( 25,  20,  20)  /* k */,
    PIX(255, 255, 255)  /* e */,
    PIX(140,  80,  10)  /* o */
};
static const char ART_SEAHORSE_DATA[] =   /* 14 x 26 */
    "...oHo........"
    "...oHHooo....."
    "...oHHHHHo...."
    "...oHHHkeoooo."
    "..oHHHHHHHHHHo"
    "...oHHHHHHHHo."
    "...oHHHHHdoo.."
    "..odHHHHHo...."
    ".o.oHHHHHdo..."
    "ofodhhhhhho..."
    "ofohhhhhhdo..."
    ".ofdhhhhhho..."
    "..ohhhhhhdo..."
    "..odhhhhhho..."
    "...ohhhhhdo..."
    "..odddddddo..."
    "..oddddddo...."
    "..odddddo....."
    "..oddddo......"
    ".oddddo......."
    ".odddoo......."
    ".odddddo......"
    ".odooodo......"
    ".odddddo......"
    "..oodoo......."
    "....o.........";

static const char     ART_CRAB_KEYS[] = "sSrRko";
static const uint16_t ART_CRAB_COLS[] = {
    PIX(235, 215, 185)  /* s */,
    PIX(185, 160, 125)  /* S */,
    PIX(225,  80,  50)  /* r */,
    PIX(255, 120,  80)  /* R */,
    PIX( 15,  15,  20)  /* k */,
    PIX( 80,  45,  30)  /* o */
};
static const char ART_CRAB_DATA[] =   /* 22 x 16 */
    ".......ooo............"
    "....ooosssooo........."
    "...ossssssssso........"
    "..ossssssssssso......."
    ".ossssSSSSSssssoo.o..."
    ".osssSSSSSSSsssokoko.."
    ".ossSSSsssSSSssororo.."
    "osssSSSsssSSSsssroro.."
    ".ossSSSsssSSSsrrrorRoo"
    "oosssSSSSSSSrrrrRRRRRR"
    "ssssssSSSSSrrrrrrRRRoo"
    "ssossssssssrrrrrrrRoRo"
    "oo.osssssssrsrrrroo.o."
    "....ooosssoorororo...."
    ".......ooo.orororo...."
    "............o.o.o.....";

static const char     ART_TURTLE_A_KEYS[] = "cChpfFkeo";
static const uint16_t ART_TURTLE_A_COLS[] = {
    PIX(110, 130,  60)  /* c */,
    PIX(140, 155,  75)  /* C */,
    PIX(165, 180,  95)  /* h */,
    PIX( 80,  95,  45)  /* p */,
    PIX(175, 165, 115)  /* f */,
    PIX(120, 110,  70)  /* F */,
    PIX( 15,  15,  15)  /* k */,
    PIX(255, 255, 255)  /* e */,
    PIX( 55,  60,  30)  /* o */
};
static const char ART_TURTLE_A_DATA[] =   /* 44 x 22 */
    ".................................oooo......."
    "................................offffo......"
    "...............................offffo......."
    "................ooooooooo.....offffo........"
    ".............ooohhhhhhhhhoooooffffo........."
    "...........oohhhhhhhhhhhhhhhfffffo.........."
    "..........occcccCCCCCCCCCcccccffo..........."
    ".........occcCCCCCCCCCCCCCCCccco..ooooo....."
    "........occcCCpCCCCCpCCCCCpCCcccoofffffo...."
    ".......occcCpppppCpppppCpppppCcccfffffffo..."
    ".......occCCpppppCpppppCpppppCCccfffffkefo.."
    "......occcCCpppppCpppppCpppppCCcccfffffffo.."
    ".......occCCCCpCCCCCpCCCCCpCCCCccfffffffFo.."
    ".......occcCCCCCpppCCCpppCCCCCcccfffffffo..."
    ".......ofcccCCCpppppCpppppCCCcccoofffffo...."
    "......offfcccCCCpppCCCpppCCCccco..ooooo....."
    ".....offfoocccccCCCCCCCCCccccco............."
    "....offfo..oocccccccccccccccoo.............."
    "....offo.....ooocccccccccooo................"
    ".....oo.........ooooooooo..................."
    "............................................"
    "............................................";

static const char ART_TURTLE_B_DATA[] =   /* 44 x 22 */
    "............................................"
    "............................................"
    "............................................"
    "................ooooooooo..................."
    "....oo.......ooohhhhhhhhhooo................"
    "...offoo...oohhhhhhhhhhhhhhhoo.............."
    "...offffooocccccCCCCCCCCCccccco............."
    "....ooffffcccCCCCCCCCCCCCCCCccco..ooooo....."
    "......offcccCCpCCCCCpCCCCCpCCcccoofffffo...."
    ".......occcCpppppCpppppCpppppCcccfffffffo..."
    ".......occCCpppppCpppppCpppppCCccfffffkefo.."
    "......occcCCpppppCpppppCpppppCCcccfffffffo.."
    ".......occCCCCpCCCCCpCCCCCpCCCCccfffffffFo.."
    ".......occcCCCCCpppCCCpppCCCCCcccfffffffo..."
    "........occcCCCpppppCpppppCCCcccoofffffo...."
    ".........occcCCCpppCCCpppCCCcccffoooooo....."
    "..........occcccCCCCCCCCCcccccffffo........."
    "...........oocccccccccccccccoooffffo........"
    ".............ooocccccccccooo...oofffo......."
    "................ooooooooo........offo......."
    "..................................oo........"
    "............................................";

static const char     ART_GRAMMA_KEYS[] = "pLPyYkeo";
static const uint16_t ART_GRAMMA_COLS[] = {
    PIX(150,  60, 200)  /* p */,
    PIX(185, 105, 230)  /* L */,
    PIX(120,  40, 170)  /* P */,
    PIX(255, 215,  40)  /* y */,
    PIX(255, 240, 130)  /* Y */,
    PIX( 20,  15,  30)  /* k */,
    PIX(255, 255, 255)  /* e */,
    PIX( 60,  20,  70)  /* o */
};
static const char ART_GRAMMA_DATA[] =   /* 20 x 10 */
    ".......oooooooo....."
    "o....ooYPPPPPkko...."
    "Yoo.oYYYLLLLLLLPo..."
    "yyyo.oyyppppppppeo.."
    "yyyyoyyypppppppkkpo."
    "yyyyyyyyppppppppkppo"
    "yyyooyyyppppppppppo."
    "yoo..oyypppppppppo.."
    "o.....oopppppppoo..."
    "........ooooooo.....";

static const char     ART_MANDARIN_KEYS[] = "rbgakeo";
static const uint16_t ART_MANDARIN_COLS[] = {
    PIX(255, 125,  30)  /* r */,
    PIX( 40, 110, 230)  /* b */,
    PIX( 60, 200, 150)  /* g */,
    PIX(255, 160,  70)  /* a */,
    PIX( 15,  15,  25)  /* k */,
    PIX(255, 255, 255)  /* e */,
    PIX( 30,  40,  90)  /* o */
};
static const char ART_MANDARIN_DATA[] =   /* 22 x 14 */
    ".......oaaaabo........"
    "......obaabbaao......."
    "..ooo.oaaaaagao......."
    ".obbboagaagrrbbooo...."
    "oaaaaaorrrrbbrrrrboo.."
    "oagagarbbbbrrgrggrkeo."
    "gaaaargrrrrgrrrrrgkrro"
    "abaabbrrggrrbbrrbrrggo"
    "baaaarbrrrrbrrrrrrbrro"
    "ogaaagrrbbrrgrrrgrrbbo"
    "oabbbaorrrrgrrbbrrgro."
    ".oaaao.oaarrbrrooooo.."
    "..ooo..oaabaaao......."
    "........oooooo........";

static const char     ART_HAWK_KEYS[] = "rlRkweo";
static const uint16_t ART_HAWK_COLS[] = {
    PIX(235,  35,  40)  /* r */,
    PIX(255,  95,  85)  /* l */,
    PIX(195,  25,  35)  /* R */,
    PIX( 25,  10,  15)  /* k */,
    PIX(255, 235, 235)  /* w */,
    PIX(255, 255, 255)  /* e */,
    PIX( 80,  10,  15)  /* o */
};
static const char ART_HAWK_DATA[] =   /* 20 x 12 */
    ".....owoooowo.owo..."
    ".....oRRRRRRRoRo...."
    "oo..oRRRRRRRRRRRo..."
    "RRo..ookkkkkkkklo..."
    "RRRo.oklllllllkkko.."
    "RRRRokrrrrrrrrkekro."
    "RRRRrrrrrrrrrrkkkrro"
    "RRRoorrrrrrrrrrrrro."
    "Roo..orrrrrrrrrrro.."
    "o.....oRRRRRRRRRo..."
    ".......oRRRRoooo...."
    "........oooo........";

static const char     ART_WRASSE_KEYS[] = "wbBkeo";
static const uint16_t ART_WRASSE_COLS[] = {
    PIX(235, 240, 250)  /* w */,
    PIX( 60, 150, 245)  /* b */,
    PIX( 30,  90, 220)  /* B */,
    PIX( 15,  15,  30)  /* k */,
    PIX(255, 255, 255)  /* e */,
    PIX( 20,  40,  90)  /* o */
};
static const char ART_WRASSE_DATA[] =   /* 22 x 8 */
    ".........oooooo......."
    "oo......owwwwwwoo....."
    "BBo.oooobwwwwwwwwoooo."
    "Bkkokkkkkwwwwwwwwwewwo"
    "Bkkkkkkkkkkkkkkkkkkkkk"
    "Bkookkkkkwwwwwwwwwwwwo"
    "oo..oooobwwwwwwwwoooo."
    "........ooooooooo.....";

static const ArtPic ART_BUILTIN[ART_COUNT] = {
    { "CLOWNFISH", 24, 14, ART_CLOWN_DATA, ART_CLOWN_KEYS, ART_CLOWN_COLS,
      sizeof ART_CLOWN_KEYS - 1 },
    { "BLUE TANG", 26, 16, ART_BTANG_DATA, ART_BTANG_KEYS, ART_BTANG_COLS,
      sizeof ART_BTANG_KEYS - 1 },
    { "YELLOW TANG", 22, 20, ART_YTANG_DATA, ART_YTANG_KEYS, ART_YTANG_COLS,
      sizeof ART_YTANG_KEYS - 1 },
    { "BUTTERFLYFISH", 22, 18, ART_BUTTERFLY_DATA, ART_BUTTERFLY_KEYS, ART_BUTTERFLY_COLS,
      sizeof ART_BUTTERFLY_KEYS - 1 },
    { "PUFFERFISH", 22, 14, ART_PUFFER_DATA, ART_PUFFER_KEYS, ART_PUFFER_COLS,
      sizeof ART_PUFFER_KEYS - 1 },
    { "PUFFERFISH BIG", 24, 22, ART_PUFFER_BIG_DATA, ART_PUFFER_KEYS, ART_PUFFER_COLS,
      sizeof ART_PUFFER_KEYS - 1 },
    { "SEAHORSE", 14, 26, ART_SEAHORSE_DATA, ART_SEAHORSE_KEYS, ART_SEAHORSE_COLS,
      sizeof ART_SEAHORSE_KEYS - 1 },
    { "HERMIT CRAB", 22, 16, ART_CRAB_DATA, ART_CRAB_KEYS, ART_CRAB_COLS,
      sizeof ART_CRAB_KEYS - 1 },
    { "SEA TURTLE A", 44, 22, ART_TURTLE_A_DATA, ART_TURTLE_A_KEYS, ART_TURTLE_A_COLS,
      sizeof ART_TURTLE_A_KEYS - 1 },
    { "SEA TURTLE B", 44, 22, ART_TURTLE_B_DATA, ART_TURTLE_A_KEYS, ART_TURTLE_A_COLS,
      sizeof ART_TURTLE_A_KEYS - 1 },
    { "ROYAL GRAMMA", 20, 10, ART_GRAMMA_DATA, ART_GRAMMA_KEYS, ART_GRAMMA_COLS,
      sizeof ART_GRAMMA_KEYS - 1 },
    { "MANDARINFISH", 22, 14, ART_MANDARIN_DATA, ART_MANDARIN_KEYS, ART_MANDARIN_COLS,
      sizeof ART_MANDARIN_KEYS - 1 },
    { "FLAME HAWKFISH", 20, 12, ART_HAWK_DATA, ART_HAWK_KEYS, ART_HAWK_COLS,
      sizeof ART_HAWK_KEYS - 1 },
    { "CLEANER WRASSE", 22, 8, ART_WRASSE_DATA, ART_WRASSE_KEYS, ART_WRASSE_COLS,
      sizeof ART_WRASSE_KEYS - 1 },
};

#endif /* ART_CONST_H */
