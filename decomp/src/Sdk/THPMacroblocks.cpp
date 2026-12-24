#include "Sdk/THPCosine.hpp"

#include "Sdk/OS.hpp"

// The second half of the THP decoder: rows of macroblocks. The first half is Sdk/THPDecoder.

void THPRow640(THPDecoder* decoder) {
    u8 column;
    u32 left;
    LCQueueWait(3);
    for (column = 0; column < decoder->mMacroblocksPerRow; column++) {
        THPReadBlockY(decoder, decoder->mBlocks[0]);
        THPReadBlockY(decoder, decoder->mBlocks[1]);
        THPReadBlockY(decoder, decoder->mBlocks[2]);
        THPReadBlockY(decoder, decoder->mBlocks[3]);
        THPReadBlockU(decoder, decoder->mBlocks[4]);
        THPReadBlockV(decoder, decoder->mBlocks[5]);

        gThpPlane = gThpLines640[0];
        gThpWidth = 640;
        left = column * 16;
        gThpQuantizer = decoder->mQuantizers[decoder->mComponents[0].mQuantizer];
        Transform(decoder->mBlocks[0], left);
        Transform(decoder->mBlocks[1], left + 8);
        TransformLow(decoder->mBlocks[2], left);
        TransformLow(decoder->mBlocks[3], left + 8);

        gThpPlane = gThpLines640[1];
        gThpWidth = 320;
        left /= 2;
        gThpQuantizer = decoder->mQuantizers[decoder->mComponents[1].mQuantizer];
        Transform(decoder->mBlocks[4], left);

        gThpPlane = gThpLines640[2];
        gThpQuantizer = decoder->mQuantizers[decoder->mComponents[2].mQuantizer];
        Transform(decoder->mBlocks[5], left);

        if (decoder->mRestarts) {
            decoder->mUntilRestart--;
            if (decoder->mUntilRestart == 0) {
                decoder->mUntilRestart = decoder->mRestartInterval;
                decoder->mBit = ((decoder->mBit + 6) & ~7) + 1;
                if (decoder->mBit > 32) decoder->mBit = 33;
                decoder->mComponents[0].mLastDc = 0;
                decoder->mComponents[1].mLastDc = 0;
                decoder->mComponents[2].mLastDc = 0;
            }
        }
    }

    LCStoreData(decoder->mPlanes[0], gThpLines640[0], 640 * 16);
    LCStoreData(decoder->mPlanes[1], gThpLines640[1], 320 * 8);
    LCStoreData(decoder->mPlanes[2], gThpLines640[2], 320 * 8);
    decoder->mPlanes[0] += 640 * 16;
    decoder->mPlanes[1] += 320 * 8;
    decoder->mPlanes[2] += 320 * 8;
}

void THPRow(THPDecoder* decoder, u32 width) {
    u8 column;
    u32 left;
    LCQueueWait(3);
    for (column = 0; column < decoder->mMacroblocksPerRow; column++) {
        THPReadBlockY(decoder, decoder->mBlocks[0]);
        THPReadBlockY(decoder, decoder->mBlocks[1]);
        THPReadBlockY(decoder, decoder->mBlocks[2]);
        THPReadBlockY(decoder, decoder->mBlocks[3]);
        THPReadBlockU(decoder, decoder->mBlocks[4]);
        THPReadBlockV(decoder, decoder->mBlocks[5]);

        gThpPlane = gThpLines640[0];
        gThpWidth = width;
        left = column * 16;
        gThpQuantizer = decoder->mQuantizers[decoder->mComponents[0].mQuantizer];
        Transform(decoder->mBlocks[0], left);
        Transform(decoder->mBlocks[1], left + 8);
        TransformLow(decoder->mBlocks[2], left);
        TransformLow(decoder->mBlocks[3], left + 8);

        gThpPlane = gThpLines640[1];
        gThpWidth = width / 2;
        left /= 2;
        gThpQuantizer = decoder->mQuantizers[decoder->mComponents[1].mQuantizer];
        Transform(decoder->mBlocks[4], left);

        gThpPlane = gThpLines640[2];
        gThpQuantizer = decoder->mQuantizers[decoder->mComponents[2].mQuantizer];
        Transform(decoder->mBlocks[5], left);

        if (decoder->mRestarts) {
            decoder->mUntilRestart--;
            if (decoder->mUntilRestart == 0) {
                decoder->mUntilRestart = decoder->mRestartInterval;
                decoder->mBit = ((decoder->mBit + 6) & ~7) + 1;
                if (decoder->mBit > 32) decoder->mBit = 33;
                decoder->mComponents[0].mLastDc = 0;
                decoder->mComponents[1].mLastDc = 0;
                decoder->mComponents[2].mLastDc = 0;
            }
        }
    }

    LCStoreData(decoder->mPlanes[0], gThpLines640[0], width / 16 * 256);
    LCStoreData(decoder->mPlanes[1], gThpLines640[1], width / 16 * 64);
    LCStoreData(decoder->mPlanes[2], gThpLines640[2], width / 16 * 64);
    decoder->mPlanes[0] += width / 16 * 256;
    decoder->mPlanes[1] += width / 16 * 64;
    decoder->mPlanes[2] += width / 16 * 64;
}

#ifdef __MWERKS__

// A block: the difference to the last DC, then runs of zeros with the number behind each. Reading symbols and bits is
// assembly in the game too.

// The next symbol of the stream. Written in assembly in the game, like the other two loops over the bits below.
#define READ_SYMBOL(part, symbol, table) \
    asm { \
        lwz bit, 8(decoder); \
        addi length, table, 32; \
        lwz word, 4(decoder); \
        addi symbol, bit, 4; \
        cmpwi bit, 28; \
        rlwnm code, word, symbol, 27, 31; \
        bgt late##part; \
        lbzx symbol, table, code; \
        lbzx length, length, code; \
        cmpwi symbol, 0xFF; \
        beq longer##part; \
        add bit, bit, length; \
        stw bit, 8(decoder); \
        b done##part; \
    longer##part: \
        addi highest, table, 0x44; \
        addi bit, bit, 5; \
        li limit, 20; \
        li symbol, 5; \
        add highest, highest, limit; \
    next##part: \
        cmpwi bit, 33; \
        slwi code, code, 1; \
        beq refill##part; \
        rlwnm length, word, bit, 31, 31; \
        lwzu limit, 4(highest); \
        or code, code, length; \
        addi bit, bit, 1; \
        b compareOne##part; \
    refill##part: \
        lwz length, 0(decoder); \
        li bit, 1; \
        lwzu word, 4(length); \
        lwzu limit, 4(highest); \
        stw length, 0(decoder); \
        rlwimi code, word, 1, 31, 31; \
        stw word, 4(decoder); \
        b compare##part; \
    more##part: \
        slwi code, code, 1; \
        rlwnm length, word, bit, 31, 31; \
        lwzu limit, 4(highest); \
        or code, code, length; \
    compare##part: \
        cmpw code, limit; \
        addi bit, bit, 1; \
        addi symbol, symbol, 1; \
        bgt more##part; \
        b found##part; \
    compareOne##part: \
        cmpw code, limit; \
        addi symbol, symbol, 1; \
        bgt next##part; \
    found##part: \
        stw bit, 8(decoder); \
        slwi limit, symbol, 2; \
        add symbol, table, limit; \
        lwz highest, 0x40(table); \
        lwz limit, 0x8C(symbol); \
        add limit, limit, highest; \
        lbzx symbol, code, limit; \
        b done##part; \
    late##part: \
        cmpwi bit, 33; \
        lwz code, 0(decoder); \
        beq empty##part; \
        cmpwi bit, 32; \
        rlwnm symbol, word, symbol, 27, 31; \
        beq lastBit##part; \
        lbzx code, table, symbol; \
        lbzx length, length, symbol; \
        cmpwi code, 0xFF; \
        add symbol, bit, length; \
        beq across##part; \
        cmpwi symbol, 33; \
        stw symbol, 8(decoder); \
        bgt across##part; \
        mr symbol, code; \
        b done##part; \
    lastBit##part: \
        lwzu word, 4(code); \
        stw code, 0(decoder); \
        rlwimi symbol, word, 4, 28, 31; \
        lbzx code, table, symbol; \
        lbzx length, length, symbol; \
        stw word, 4(decoder); \
        cmpwi code, 0xFF; \
        stw length, 8(decoder); \
        beq lastBitLonger##part; \
        mr symbol, code; \
        b done##part; \
    lastBitLonger##part: \
        addi highest, table, 0x44; \
        li bit, 20; \
        add highest, highest, bit; \
        slwi code, symbol, 27; \
        li bit, 5; \
        rlwimi code, word, 31, 1, 31; \
    lastBitNext##part: \
        subfic word, bit, 31; \
        lwzu limit, 4(highest); \
        srw symbol, code, word; \
        cmpw symbol, limit; \
        addi bit, bit, 1; \
        bgt lastBitNext##part; \
        stw bit, 8(decoder); \
    look##part: \
        slwi limit, bit, 2; \
        lwz other, 0x40(table); \
        add highest, table, limit; \
        lwz limit, 0x8C(highest); \
        add limit, limit, other; \
        lbzx symbol, symbol, limit; \
        b done##part; \
    empty##part: \
        lwzu word, 4(code); \
        srwi symbol, word, 27; \
        stw code, 0(decoder); \
        lbzx bit, table, symbol; \
        lbzx length, length, symbol; \
        cmpwi bit, 0xFF; \
        stw word, 4(decoder); \
        addi length, length, 1; \
        beq emptyLonger##part; \
        stw length, 8(decoder); \
        mr symbol, bit; \
        b done##part; \
    emptyLonger##part: \
        li bit, 5; \
        li highest, 20; \
    emptyNext##part: \
        subfic code, bit, 31; \
        addi bit, bit, 1; \
        addi highest, highest, 4; \
        srw symbol, word, code; \
        add other, table, highest; \
        lwz limit, 0x44(other); \
        cmpw symbol, limit; \
        bgt emptyNext##part; \
        addi limit, bit, 1; \
        stw limit, 8(decoder); \
        b look##part; \
    across##part: \
        subfic limit, bit, 33; \
        li symbol, -1; \
        slw other, symbol, limit; \
        andc symbol, word, other; \
        addi other, table, 0x44; \
        lwz code, 0(decoder); \
        subfic highest, bit, 33; \
        addi bit, highest, 1; \
        slwi highest, highest, 2; \
        lwzu word, 4(code); \
        add other, other, highest; \
        stw code, 0(decoder); \
        slwi symbol, symbol, 1; \
        stw word, 4(decoder); \
        rlwimi symbol, word, 1, 31, 31; \
        lwzu highest, 4(other); \
        li code, 2; \
        b acrossCompare##part; \
    acrossNext##part: \
        slwi symbol, symbol, 1; \
        addi bit, bit, 1; \
        lwzu highest, 4(other); \
        add symbol, symbol, length; \
        addi code, code, 1; \
    acrossCompare##part: \
        cmpw symbol, highest; \
        rlwnm length, word, code, 31, 31; \
        bgt acrossNext##part; \
        stw code, 8(decoder); \
        slwi limit, bit, 2; \
        add highest, table, limit; \
        lwz other, 0x40(table); \
        lwz limit, 0x8C(highest); \
        add limit, limit, other; \
        lbzx symbol, symbol, limit; \
    done##part: \
    }

// The next `count` bits as a number with a sign, JPEG's way: a first bit of 0 means a negative one.
#define READ_BITS(part, value, count, word, subtract) \
    asm { \
        lwz value, 8(decoder); \
        subfic left, value, 33; \
        lwz word, 4(decoder); \
        subtract over, left, count; \
        addi shift, value, -1; \
        bgt split##part; \
        add rest, value, count; \
        slw value, word, shift; \
        stw rest, 8(decoder); \
        subfic rest, count, 32; \
        srw value, value, rest; \
        b read##part; \
    split##part: \
        lwz value, 0(decoder); \
        slw rest, word, shift; \
        lwzu word, 4(value); \
        addi over, over, 1; \
        stw word, 4(decoder); \
        srw word, word, left; \
        stw value, 0(decoder); \
        add rest, word, rest; \
        stw over, 8(decoder); \
        subfic over, count, 32; \
        srw value, rest, over; \
    read##part: \
    }

void THPReadBlockY(register THPDecoder* decoder, register s16* block) {
    register s32 count;
    __dcbz(block, 0);
    {
        register s32 limit;
        register s32* highest;
        register s32 other;
        register s32 code;
        register s32 length;
        register s32 word;
        register s32 bit;
        register THPHuffman* table = gThpDcY;
        READ_SYMBOL(Dc, count, table)
    }
    __dcbz(block, 32);
    register s32 word;
    register s32 value = 0;
    __dcbz(block, 64);
    if (count) {
        register s32 rest;
        register s32 left;
        register s32 over;
        register s32 shift;
        READ_BITS(DcBits, value, count, word, subfc.)
        word = __cntlzw(s16(value));
        if (word > 32 - count) value += (-1 << count) + 1;
    }
    __dcbz(block, 96);
    block[0] = decoder->mComponents[0].mLastDc += value;

    {
        register u32 word;
        register s32 i;
        register s32 bit;
        register const u8* lengths;
        register const THPHuffman* table;
        register s32 highest;
        register const u8* order;
        register s32 limit;
        register s32 code;
        register s32 length;
        register s32 symbol;
        register s32 extra;
        table = gThpAcY;
        asm {
            lwz bit, 8(decoder)
            addi lengths, table, 0x20
            lwz word, 4(decoder)
            li i, 1
            lis highest, kThpOrder@ha
            addi order, highest, kThpOrder@l
            b test
        loop:
            addi length, bit, 4
            cmpwi bit, 0x1c
            rlwnm code, word, length, 0x1b, 0x1f
            bgt late
            lbzx symbol, table, code
            lbzx length, lengths, code
            cmpwi symbol, 0xff
            beq longer
            add bit, bit, length
            b done
        longer:
            addi bit, bit, 5
            addi highest, table, 0x44
            li limit, 0x14
            li length, 5
            addi highest, highest, 0x14
        next:
            cmpwi bit, 0x21
            slwi code, code, 1
            beq refill
            rlwnm symbol, word, bit, 0x1f, 0x1f
            lwzu limit, 4(highest)
            or code, code, symbol
            addi bit, bit, 1
            b compareOne
        refill:
            lwz symbol, 0(decoder)
            li bit, 1
            lwzu word, 4(symbol)
            lwzu limit, 4(highest)
            stw symbol, 0(decoder)
            rlwimi code, word, 1, 0x1f, 0x1f
            b compare
        more:
            slwi code, code, 1
            rlwnm symbol, word, bit, 0x1f, 0x1f
            lwzu limit, 4(highest)
            or code, code, symbol
        compare:
            cmpw code, limit
            addi bit, bit, 1
            addi length, length, 1
            bgt more
            b found
        compareOne:
            cmpw code, limit
            addi length, length, 1
            bgt next
        found:
            slwi highest, length, 2
            lwz limit, 0x40(table)
            add highest, table, highest
            lwz highest, 0x8c(highest)
            add highest, highest, limit
            lbzx symbol, code, highest
            b done
        late:
            cmpwi bit, 0x21
            lwz code, 0(decoder)
            beq empty
            cmpwi bit, 0x20
            rlwnm length, word, length, 0x1b, 0x1f
            beq lastBit
            lbzx symbol, table, length
            lbzx extra, lengths, length
            cmpwi symbol, 0xff
            add length, bit, extra
            beq across
            cmpwi length, 0x21
            bgt across
            mr bit, length
            b done
        empty:
            lwzu word, 4(code)
            srwi length, word, 0x1b
            stw code, 0(decoder)
            lbzx symbol, table, length
            lbzx code, lengths, length
            cmpwi symbol, 0xff
            addi bit, code, 1
            beq emptyLonger
            b done
        emptyLonger:
            li symbol, 5
            li bit, 0x14
        emptyNext:
            subfic code, symbol, 0x1f
            addi symbol, symbol, 1
            addi bit, bit, 4
            srw length, word, code
            add code, table, bit
            lwz highest, 0x44(code)
            cmpw length, highest
            bgt emptyNext
            lwz limit, 0x40(table)
            addi bit, symbol, 1
            lwz highest, 0x8c(code)
            add highest, highest, limit
            lbzx symbol, length, highest
            b done
        lastBit:
            lwzu word, 4(code)
            stw code, 0(decoder)
            rlwimi length, word, 4, 0x1c, 0x1f
            lbzx symbol, table, length
            lbzx bit, lengths, length
            cmpwi symbol, 0xff
            beq lastBitLonger
            b done
        lastBitLonger:
            addi highest, table, 0x44
            li bit, 0x14
            addi highest, highest, 0x14
            slwi code, length, 0x1b
            li bit, 5
            rlwimi code, word, 0x1f, 1, 0x1f
        lastBitNext:
            subfic symbol, bit, 0x1f
            lwzu limit, 4(highest)
            srw length, code, symbol
            cmpw length, limit
            addi bit, bit, 1
            bgt lastBitNext
            slwi highest, bit, 2
            lwz limit, 0x40(table)
            add highest, table, highest
            lwz highest, 0x8c(highest)
            add highest, highest, limit
            lbzx symbol, length, highest
            b done
        across:
            subfic highest, bit, 0x21
            li limit, -1
            slw highest, limit, highest
            andc length, word, highest
            addi highest, table, 0x44
            lwz code, 0(decoder)
            subfic limit, bit, 0x21
            addi symbol, limit, 1
            slwi limit, limit, 2
            lwzu word, 4(code)
            add highest, highest, limit
            stw code, 0(decoder)
            slwi length, length, 1
            rlwimi length, word, 1, 0x1f, 0x1f
            lwzu limit, 4(highest)
            li bit, 2
            b acrossCompare
        acrossNext:
            slwi length, length, 1
            addi symbol, symbol, 1
            lwzu limit, 4(highest)
            add length, length, extra
            addi bit, bit, 1
        acrossCompare:
            cmpw length, limit
            rlwnm extra, word, bit, 0x1f, 0x1f
            bgt acrossNext
            slwi highest, symbol, 2
            lwz limit, 0x40(table)
            add highest, table, highest
            lwz highest, 0x8c(highest)
            add highest, highest, limit
            lbzx symbol, length, highest
        done:
            andi. extra, symbol, 0xf
            srawi symbol, symbol, 4
            beq zeros
            add i, i, symbol
            subfic length, bit, 0x21
            subfc. code, length, extra
            addi highest, bit, -1
            bgt split
            add bit, bit, extra
            slw limit, word, highest
            subfic highest, extra, 0x20
            srw symbol, limit, highest
            b read
        split:
            lwz limit, 0(decoder)
            slw highest, word, highest
            lwzu word, 4(limit)
            addi bit, code, 1
            stw limit, 0(decoder)
            srw limit, word, length
            add highest, limit, highest
            subfic code, extra, 0x20
            srw symbol, highest, code
        read:
            cntlzw limit, symbol
            subfic highest, extra, 0x20
            cmpw limit, highest
            ble positive
            li highest, -1
            slw highest, highest, extra
            add symbol, highest, symbol
            addi symbol, symbol, 1
        positive:
            add highest, order, i
            lbz highest, 0(highest)
            extsh limit, symbol
            slwi highest, highest, 1
            sthx limit, block, highest
            b step
        zeros:
            cmpwi symbol, 0xf
            bne finish
            addi i, i, 0xf
        step:
            addi i, i, 1
        test:
            cmpwi i, 0x40
            blt loop
        finish:
            stw bit, 8(decoder)
            stw word, 4(decoder)
        }
    }
}

void THPReadBlockU(register THPDecoder* decoder, register s16* block) {
    register s32 count;
    __dcbz(block, 0);
    {
        register s32 limit;
        register s32* highest;
        register s32 other;
        register s32 code;
        register s32 length;
        register s32 word;
        register s32 bit;
        register THPHuffman* table = gThpDcU;
        READ_SYMBOL(Dc, count, table)
    }
    __dcbz(block, 32);
    register s32 work;
    register s32 change = 0;
    __dcbz(block, 64);
    if (count) {
        register s32 rest;
        register s32 left;
        register s32 over;
        register s32 shift;
        READ_BITS(DcBits, change, count, work, subfc.)
        work = __cntlzw(s16(change));
        if (work > 32 - count) change += (-1 << count) + 1;
    }
    __dcbz(block, 96);

    // In the order of their registers. The table's address is set in assembly: the compiler would give it another one.
    register s32 limit;
    register s32 rest;
    register s32 symbol;
    register s32 place;
    register s32 i;
    register s32* highest;
    register s32 bits;
    register const u8* order;
    register s32 other;
    register s32 value;
    register s32 code;
    register s32 left;
    register s32 length;
    register s32 over;
    register s32 word;
    register s32 shift;
    register s32 bit;
    register THPHuffman* table;
    rest = decoder->mComponents[1].mLastDc;
    asm {
        lis place, kThpOrder@ha
        addi order, place, kThpOrder@l
    }
    block[0] = decoder->mComponents[1].mLastDc = rest + change;
    for (i = 1; i < 64; i++) {
        table = gThpAcU;
        READ_SYMBOL(Ac, symbol, table)
        value = symbol >> 4;
        bits = symbol & 15;
        if (bits) {
            i += value;
            READ_BITS(AcBits, value, bits, place, subf.)
            place = __cntlzw(value);
            if (place > 32 - bits) value += (-1 << bits) + 1;
            asm {
                add place, order, i
                lbz rest, 0(place)
            }
            block[rest] = value;
        } else {
            if (value != 15) break;
            i += 15;
        }
    }
}

void THPReadBlockV(register THPDecoder* decoder, register s16* block) {
    register s32 count;
    __dcbz(block, 0);
    {
        register s32 limit;
        register s32* highest;
        register s32 other;
        register s32 code;
        register s32 length;
        register s32 word;
        register s32 bit;
        register THPHuffman* table = gThpDcV;
        READ_SYMBOL(Dc, count, table)
    }
    __dcbz(block, 32);
    register s32 work;
    register s32 change = 0;
    __dcbz(block, 64);
    if (count) {
        register s32 rest;
        register s32 left;
        register s32 over;
        register s32 shift;
        READ_BITS(DcBits, change, count, work, subf.)
        work = __cntlzw(s16(change));
        if (work > 32 - count) change += (-1 << count) + 1;
    }
    __dcbz(block, 96);

    // In the order of their registers. The table's address is set in assembly: the compiler would give it another one.
    register s32 limit;
    register s32 rest;
    register s32 symbol;
    register s32 place;
    register s32 i;
    register s32* highest;
    register s32 bits;
    register const u8* order;
    register s32 other;
    register s32 value;
    register s32 code;
    register s32 left;
    register s32 length;
    register s32 over;
    register s32 word;
    register s32 shift;
    register s32 bit;
    register THPHuffman* table;
    rest = decoder->mComponents[2].mLastDc;
    asm {
        lis place, kThpOrder@ha
        addi order, place, kThpOrder@l
    }
    block[0] = decoder->mComponents[2].mLastDc = rest + change;
    for (i = 1; i < 64; i++) {
        table = gThpAcV;
        READ_SYMBOL(Ac, symbol, table)
        value = symbol >> 4;
        bits = symbol & 15;
        if (bits) {
            i += value;
            READ_BITS(AcBits, value, bits, place, subf.)
            place = __cntlzw(value);
            if (place > 32 - bits) value += (-1 << bits) + 1;
            asm {
                add place, order, i
                lbz rest, 0(place)
            }
            block[rest] = value;
        } else {
            if (value != 15) break;
            i += 15;
        }
    }
}

#else

// The same three functions in C++, which is what the test runs compare.

static const u32 kLongerCode = 0xFF;
static const u32 kNoBitsLeft = 33;

static void NextWord(THPDecoder* decoder) {
    decoder->mWord = *++decoder->mStream;
}

static u32 BitOf(u32 word, u32 bit) { return word >> (32 - bit) & 1; }

// The next symbol of the stream: by the first five bits, or with a longer code bit by bit
static s32 ReadSymbol(THPDecoder* decoder, const THPHuffman* table) {
    const u32 bit = decoder->mBit;
    const u32 word = decoder->mWord;
    s32 code;
    u32 length;

    if (bit <= 28) {
        code = word >> (28 - bit) & 31;
        if (table->mSymbols[code] != kLongerCode) {
            decoder->mBit = bit + table->mLengths[code];
            return table->mSymbols[code];
        }
        u32 at = bit + 5;
        length = 5;
        do {
            if (at == kNoBitsLeft) {
                NextWord(decoder);
                at = 1;
            }
            code = code << 1 | BitOf(decoder->mWord, at++);
            length++;
        } while (code > table->mHighest[length]);
        decoder->mBit = at;
    } else if (bit == kNoBitsLeft) {
        NextWord(decoder);
        code = decoder->mWord >> 27;
        if (table->mSymbols[code] != kLongerCode) {
            decoder->mBit = table->mLengths[code] + 1;
            return table->mSymbols[code];
        }
        length = 5;
        do {
            length++;
            code = decoder->mWord >> (32 - length);
        } while (code > table->mHighest[length]);
        decoder->mBit = length + 1;
    } else if (bit == 32) {
        const u32 last = word << 31;
        NextWord(decoder);
        code = (last | decoder->mWord >> 1) >> 27;
        if (table->mSymbols[code] != kLongerCode) {
            decoder->mBit = table->mLengths[code];
            return table->mSymbols[code];
        }
        length = 5;
        do {
            length++;
            code = (last | decoder->mWord >> 1) >> (32 - length);
        } while (code > table->mHighest[length]);
        decoder->mBit = length;
    } else {
        // Two to four bits are left; the word's first ones stand in for the others and must not matter.
        const u32 left = kNoBitsLeft - bit;
        const u32 five = (word << (bit - 1) | word >> left) >> 27;
        const u32 end = bit + table->mLengths[five];
        if (table->mSymbols[five] != kLongerCode && end <= kNoBitsLeft) {
            decoder->mBit = end;
            return table->mSymbols[five];
        }
        NextWord(decoder);
        code = (word & ((1 << left) - 1)) << 1 | decoder->mWord >> 31;
        length = left + 1;
        u32 at = 2;
        while (code > table->mHighest[length]) {
            code = code << 1 | BitOf(decoder->mWord, at++);
            length++;
        }
        decoder->mBit = at;
    }
    return table->mValues[code + table->mOffset[length]];
}

// The next `count` bits, as they are
static s32 ReadBits(THPDecoder* decoder, s32 count) {
    const u32 bit = decoder->mBit;
    const s32 left = kNoBitsLeft - bit;
    if (count <= left) {
        decoder->mBit = bit + count;
        return decoder->mWord << (bit - 1) >> (32 - count);
    }
    const u32 first = u32(u64(decoder->mWord) << (bit - 1));
    NextWord(decoder);
    decoder->mBit = count - left + 1;
    return ((decoder->mWord >> left) + first) >> (32 - count);
}

// JPEG's way to write a sign: a first bit of 0 means a negative number.
static s32 WithSign(s32 value, s32 count) {
    return u32(value) >> (count - 1) == 0 ? value + (-1 << count) + 1 : value;
}

static inline void ReadBlock(THPDecoder* decoder, s16* block, const THPHuffman* dc, const THPHuffman* ac,
                             THPComponent* component) {
    for (int i = 0; i < 128; i += 32) __builtin_ppc_dcbz(reinterpret_cast<u8*>(block) + i);

    const s32 count = ReadSymbol(decoder, dc);
    const s32 change = count ? WithSign(ReadBits(decoder, count), count) : 0;
    block[0] = component->mLastDc += change;

    for (s32 i = 1; i < 64; i++) {
        const s32 symbol = ReadSymbol(decoder, ac);
        const s32 skipped = symbol >> 4;
        const s32 bits = symbol & 15;
        if (bits) {
            i += skipped;
            block[kThpOrder[i]] = WithSign(ReadBits(decoder, bits), bits);
        } else {
            if (skipped != 15) break;
            i += 15;
        }
    }
}

void THPReadBlockY(THPDecoder* decoder, s16* block) {
    ReadBlock(decoder, block, gThpDcY, gThpAcY, &decoder->mComponents[0]);
}
void THPReadBlockU(THPDecoder* decoder, s16* block) {
    ReadBlock(decoder, block, gThpDcU, gThpAcU, &decoder->mComponents[1]);
}
void THPReadBlockV(THPDecoder* decoder, s16* block) {
    ReadBlock(decoder, block, gThpDcV, gThpAcV, &decoder->mComponents[2]);
}

#endif
