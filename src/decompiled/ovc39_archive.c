/*
 * ovc39_archive.c - recovered from STRONG.EXE
 * memory block: OVC39_archive.c
 * range: 690b:0000 - 690b:0bcf
 * functions: 4
 */
#include "recovered.h"


/* 690b:0000 */

/* Loads an archive entry, allocates a buffer of its recorded size and copies it there. */

int __cdecl16far ovc39_loadArchiveEntry(byte fileId)

{
  uint32_t entryPtr;
  far_t handle;
  stg_tmp_t *loadedGfx;     /* the archive record ovr_stshLoadGfx returns */
  stg_tmp_t *dxGfx;          /* the record pointer the image holds in DX at entry */
  uint16_t archiveSeg;
  int entryOfs;
  uint16_t entrySeg;
  bool carry;
  word wStack_e;
  int sizeHi;               /* the high word of the record's size */
  char *buf;
  stg_tmp_t *gfxSegTmp;      /* the record whose segment the copies use */
  
  if (fileId < 0x22) {
    archiveSeg = 0x2410;
    handle.seg = *(uint16_t *)((uint)fileId * 4 + -0x6c6e);
    handle.ofs = *(uint16_t *)((uint)fileId * 4 + -0x6c70);
    loadedGfx = stshLoadGfx(handle);
    entryPtr = *(uint32_t *)((uint)fileId * 4 + -0x6c70);
    entrySeg = (uint16_t)((ulong)entryPtr >> 0x10);
    entryOfs = (int)entryPtr;
    sizeHi = *(int *)(entryOfs + 7);
    wStack_e = *(uint *)(entryOfs + 5);
    if (wStack_e == 0 && sizeHi == 0) {
      carry = 0xfffe < wStack_e;
      wStack_e = wStack_e + 1;
      sizeHi = sizeHi + (uint)carry;
    }
    gfxSegTmp = loadedGfx;
    buf = stshAlloc(CONCAT22(sizeHi,wStack_e));
    _fmemmove((char far *)MK_FP(gfxSegTmp,buf),(char far *)MK_FP(archiveSeg,loadedGfx),wStack_e);
  }
  else {
    buf = stshAlloc(1);
    wStack_e = 1;
    gfxSegTmp = dxGfx;
  }
  buf[wStack_e - 1] = '\0';
  return (int)buf;
}



/* 690b:00d1 */

/* Returns "lord" or "lady" for the first leader with a level, from the sheet's gender byte. */

char * __cdecl16far ovc39_lordOrLady(void)

{
  byte firstLeader;         /* ovr_manage_findFirstLeader's index, or 0xff */
  char *titleStr;           /* "lord" or "lady", which the function returns */
  
  firstLeader = manage_findFirstLeader();
  if ((firstLeader == 0xff) || ((GLeaderSheets[firstLeader])->gender == '\0')) {
    titleStr = (char *)"lord";
  }
  else {
    titleStr = (char *)"lady";
  }
  return titleStr;
}



/* 690b:0111 */

/* Finds the building covering (x,y) by scanning left up to four columns for a unit whose
   bldtp_t.size spans it. */

uint16_t __cdecl16far ovc39_findBuildingAt(int x,uint16_t y)

{
  byte unitType;            /* ovr_ovc45_getUnitType's type byte */
  short unitIdx;            /* ovr_ovc45_getUnitIndex's result */
  byte xBack;                /* 0 .. 3, how far left the cell is probed */
  
  xBack = 0;
  while( true ) {
    if (3 < xBack) {
      return 0;
    }
    unitType = ovc45_getUnitType(x - (uint)xBack,y);
    if ((unitType != 0) && (xBack < BuildingTypes[unitType].size)) break;
    xBack = xBack + 1;
  }
  unitIdx = ovc45_getUnitIndex(x - (uint)xBack,y);
  return unitIdx;
}



/* 690b:0180 */

/* [R2] string "halfling castle" */

void __cdecl16far ovc39_textHalflingCastle(byte partyIndex)

{
  far_t handle;
  far_t handle_00;
  far_t handle_01;
  far_t handle_02;
  far_t handle_03;
  far_t handle_04;
  far_t handle_05;
  far_t handle_06;
  uint recordIdx;
  uint nearFlag;
  int unitIndex;
  char *textPtr;
  char *nameOfs;
  unit_t *units;
  int rowOffset;
  int storedHi;
  static char msg[64];   /* DGROUP-backed formatting buffer */
  byte foodStoredLevel;
  byte housingLevel;
  byte incomeLevel;
  byte foodProdLevel;
  byte slot;
  byte unitType;
  byte unitBldType;
  uint seedAligned;
  int archEntry;
  char *name;
  
  if ((partyIndex != 0xff) &&
     (*((char far *)GLeaderSheets[partyIndex] + 0x3f) == '\0')) {
    seedAligned = alignUp4(GfxRndSeed);
    for (slot = 0; slot < 4; slot = slot + 1) {
      for (rowOffset = -2; rowOffset < 2; rowOffset = rowOffset + 1) {
        recordIdx = ovc23_findRecordAt(seedAligned + rowOffset,GfxRndSeed2,(char)GfxRndSeed2);
        if (recordIdx == 0xffff) {
          unitIndex = ovc39_findBuildingAt(seedAligned + rowOffset,GfxRndSeed2);
          units = GUnits;
          unitBldType = (units + unitIndex)->bldType;
          nameOfs = (char *)0x26510;
          unitType = units[unitIndex].unitType;
          if ((((slot == 0) &&
               (nameOfs = (char *)0x2627a,
               *(char *)((int)*(uint32_t *)((uint)unitType << 2) + 0x3f) == '\0')) &&
              (0xf7 < unitIndex)) && (nameOfs = (char *)0x26510, units[unitIndex].level < 8)) {
            nameOfs = (char *)&AgntAnms[0x88].missileDy;
            if ((BuildingTypes[unitBldType].flags2 & 0x80) == 0) {
              archEntry = ovc39_loadArchiveEntry(8);
            }
            else {
              archEntry = ovc39_loadArchiveEntry(9);
            }
            name = nameOfs;
            textPtr = ovc39_lordOrLady();
            textPtr = stsprintf(msg,(char *)CONCAT22(archEntry,_SS),
                                   (char *)CONCAT22(textPtr,name),(char)nameOfs);
            drawString(textPtr,(uint16_t)nameOfs,(char)nameOfs);
            (*(uint8_t *)((uint8_t *)&(handle.seg))) = (char)name;
            handle.ofs = archEntry;
            (*(uint8_t *)((uint8_t *)&(handle.seg) + 1)) = (char)((uint)name >> 8);
            stshFree(handle);
            return;
          }
          if (((slot == 1) && (unitIndex < 0xf8)) &&
             (nameOfs = (char *)&AgntAnms[0x88].missileDy,
             (BuildingTypes[unitBldType].flags2 & 2) != 0)) {
            archEntry = ovc39_loadArchiveEntry(10);
            name = nameOfs;
            textPtr = ovc39_lordOrLady();
            textPtr = stsprintf(msg,(char *)CONCAT22(archEntry,_SS),
                                   (char *)CONCAT22(textPtr,name),(char)nameOfs);
            drawString(textPtr,(uint16_t)nameOfs,(char)nameOfs);
            (*(uint8_t *)((uint8_t *)&(handle_00.seg))) = (char)name;
            handle_00.ofs = archEntry;
            (*(uint8_t *)((uint8_t *)&(handle_00.seg) + 1)) = (char)((uint)name >> 8);
            stshFree(handle_00);
            return;
          }
          if (((slot == 2) && (unitIndex < 0xf8)) &&
             (nameOfs = (char *)&AgntAnms[0x88].missileDy,
             (BuildingTypes[unitBldType].flags2 & 0x20) != 0)) {
            archEntry = ovc39_loadArchiveEntry(0xb);
            name = nameOfs;
            textPtr = ovc39_lordOrLady();
            textPtr = stsprintf(msg,(char *)CONCAT22(archEntry,_SS),
                                   (char *)CONCAT22(textPtr,name),(char)nameOfs);
            drawString(textPtr,(uint16_t)nameOfs,(char)nameOfs);
            (*(uint8_t *)((uint8_t *)&(handle_01.seg))) = (char)name;
            handle_01.ofs = archEntry;
            (*(uint8_t *)((uint8_t *)&(handle_01.seg) + 1)) = (char)((uint)name >> 8);
            stshFree(handle_01);
            return;
          }
          if ((slot == 3) &&
             (nearFlag = ovc45_compute4(seedAligned + rowOffset,GfxRndSeed2,(char)GfxRndSeed2),
             (char)nearFlag != '\0')) {
            archEntry = ovc39_loadArchiveEntry(0xc);
            name = nameOfs;
            textPtr = ovc39_lordOrLady();
            textPtr = stsprintf(msg,(char *)CONCAT22(archEntry,_SS),
                                   (char *)CONCAT22(textPtr,name),(char)nameOfs);
            drawString(textPtr,(uint16_t)nameOfs,(char)nameOfs);
            (*(uint8_t *)((uint8_t *)&(handle_02.seg))) = (char)name;
            handle_02.ofs = archEntry;
            (*(uint8_t *)((uint8_t *)&(handle_02.seg) + 1)) = (char)((uint)name >> 8);
            stshFree(handle_02);
            return;
          }
          if (((slot == 4) && (unitIndex < 0xf8)) &&
             (nameOfs = (char *)&AgntAnms[0x88].missileDy,
             (BuildingTypes[unitBldType].flags2 & 0x400) != 0)) {
            archEntry = ovc39_loadArchiveEntry(0xd);
            name = nameOfs;
            textPtr = ovc39_lordOrLady();
            textPtr = stsprintf(msg,(char *)CONCAT22(archEntry,_SS),
                                   (char *)CONCAT22(textPtr,name),(char)nameOfs);
            drawString(textPtr,(uint16_t)nameOfs,(char)nameOfs);
            (*(uint8_t *)((uint8_t *)&(handle_03.seg))) = (char)name;
            handle_03.ofs = archEntry;
            (*(uint8_t *)((uint8_t *)&(handle_03.seg) + 1)) = (char)((uint)name >> 8);
            stshFree(handle_03);
            return;
          }
        }
      }
    }
    if ((GLeaderSheets[partyIndex])->foodProd <
        (uint)((int)(GLeaderSheets[partyIndex])->population * 2 + (int)(GLeaderSheets[partyIndex])->population) >> 1) {
      if ((GLeaderSheets[partyIndex])->foodProd <
          (GLeaderSheets[partyIndex])->population) {
        if ((GLeaderSheets[partyIndex])->foodProd <
            (uint)((int)(GLeaderSheets[partyIndex])->population * 2 + (int)(GLeaderSheets[partyIndex])->population) >> 2) {
          if ((GLeaderSheets[partyIndex])->foodProd <
              (GLeaderSheets[partyIndex])->population >> 1) {
            if ((GLeaderSheets[partyIndex])->foodProd <
                (GLeaderSheets[partyIndex])->population >> 2) {
              foodProdLevel = 5;
            }
            else {
              foodProdLevel = 4;
            }
          }
          else {
            foodProdLevel = 3;
          }
        }
        else {
          foodProdLevel = 2;
        }
      }
      else {
        foodProdLevel = 1;
      }
    }
    else {
      foodProdLevel = 0;
    }
    storedHi = (int)((GLeaderSheets[partyIndex])->foodStored >> 16);
    if ((storedHi < 0) ||
       ((storedHi == 0 &&
        ((uint16_t)(GLeaderSheets[partyIndex])->foodStored <
         (uint)((GLeaderSheets[partyIndex])->population * 0x28))))) {
      storedHi = (int)((GLeaderSheets[partyIndex])->foodStored >> 16);
      if ((storedHi < 0) ||
         ((storedHi == 0 &&
          ((uint16_t)(GLeaderSheets[partyIndex])->foodStored <
           (uint)((GLeaderSheets[partyIndex])->population * 0x14))))) {
        storedHi = (int)((GLeaderSheets[partyIndex])->foodStored >> 16);
        if ((storedHi < 0) ||
           ((storedHi == 0 &&
            ((uint16_t)(GLeaderSheets[partyIndex])->foodStored <
             (uint)((GLeaderSheets[partyIndex])->population * 0x3c) >> 2)))) {
          storedHi = (int)((GLeaderSheets[partyIndex])->foodStored >> 16);
          if ((storedHi < 0) ||
             ((storedHi == 0 &&
              ((uint16_t)(GLeaderSheets[partyIndex])->foodStored <
               (uint)((GLeaderSheets[partyIndex])->population * 0x14) >> 1))))
          {
            storedHi = (int)((GLeaderSheets[partyIndex])->foodStored >> 16);
            if ((storedHi < 0) ||
               ((storedHi == 0 &&
                ((uint16_t)(GLeaderSheets[partyIndex])->foodStored <
                 (uint)((GLeaderSheets[partyIndex])->population * 0x14) >> 2)))
               ) {
              foodStoredLevel = 5;
            }
            else {
              foodStoredLevel = 4;
            }
          }
          else {
            foodStoredLevel = 3;
          }
        }
        else {
          foodStoredLevel = 2;
        }
      }
      else {
        foodStoredLevel = 1;
      }
    }
    else {
      foodStoredLevel = 0;
    }
    if (foodStoredLevel < foodProdLevel) {
      foodProdLevel = foodStoredLevel;
    }
    if ((GLeaderSheets[partyIndex])->housing <
        (uint)((int)(GLeaderSheets[partyIndex])->population * 2 + (int)(GLeaderSheets[partyIndex])->population) >> 1) {
      if ((GLeaderSheets[partyIndex])->housing <
          (GLeaderSheets[partyIndex])->population) {
        if ((GLeaderSheets[partyIndex])->housing <
            (uint)((int)(GLeaderSheets[partyIndex])->population * 2 + (int)(GLeaderSheets[partyIndex])->population) >> 2) {
          if ((GLeaderSheets[partyIndex])->housing <
              (GLeaderSheets[partyIndex])->population >> 1) {
            if ((GLeaderSheets[partyIndex])->housing <
                (GLeaderSheets[partyIndex])->population >> 2) {
              housingLevel = 5;
            }
            else {
              housingLevel = 4;
            }
          }
          else {
            housingLevel = 3;
          }
        }
        else {
          housingLevel = 2;
        }
      }
      else {
        housingLevel = 1;
      }
    }
    else {
      housingLevel = 0;
    }
    nameOfs = (char *)0x2627a;
    if ((uint)(GLeaderSheets[partyIndex])->income <
        (uint)((GLeaderSheets[partyIndex])->population << 1)) {
      if ((uint)(GLeaderSheets[partyIndex])->income <
          (GLeaderSheets[partyIndex])->population) {
        nameOfs = (char *)0x2627a;
        if ((uint)(GLeaderSheets[partyIndex])->income <
            (GLeaderSheets[partyIndex])->population >> 1) {
          nameOfs = (char *)0x2627a;
          if ((int)(GLeaderSheets[partyIndex])->income < 0) {
            nameOfs = (char *)0x2627a;
            if ((uint)(GLeaderSheets[partyIndex])->income <
                (uint)-(GLeaderSheets[partyIndex])->population) {
              incomeLevel = 5;
            }
            else {
              incomeLevel = 4;
            }
          }
          else {
            incomeLevel = 3;
          }
        }
        else {
          incomeLevel = 2;
        }
      }
      else {
        incomeLevel = 1;
      }
    }
    else {
      incomeLevel = 0;
    }
    if (((foodProdLevel == 0) || (foodProdLevel < housingLevel)) || (foodProdLevel < incomeLevel)) {
      if ((housingLevel == 0) || (housingLevel < incomeLevel)) {
        if (incomeLevel == 0) {
          textPtr = ovc39_lordOrLady();
          textPtr = stsprintf(msg,(char *)CONCAT22(msgFormat.ofs,_SS),
                                 (char *)CONCAT22(textPtr,msgFormat.seg),(char)nameOfs);
          drawString(textPtr,(uint16_t)nameOfs,(char)nameOfs);
        }
        else {
          archEntry = ovc39_loadArchiveEntry(incomeLevel + 0x17);
          name = nameOfs;
          textPtr = ovc39_lordOrLady();
          textPtr = stsprintf(msg,(char *)CONCAT22(archEntry,_SS),
                                 (char *)CONCAT22(textPtr,name),(char)nameOfs);
          drawString(textPtr,(uint16_t)nameOfs,(char)nameOfs);
          (*(uint8_t *)((uint8_t *)&(handle_06.seg))) = (char)name;
          handle_06.ofs = archEntry;
          (*(uint8_t *)((uint8_t *)&(handle_06.seg) + 1)) = (char)((uint)name >> 8);
          stshFree(handle_06);
        }
      }
      else {
        archEntry = ovc39_loadArchiveEntry(housingLevel + 0xd);
        name = nameOfs;
        textPtr = ovc39_lordOrLady();
        textPtr = stsprintf(msg,(char *)CONCAT22(archEntry,_SS),
                               (char *)CONCAT22(textPtr,name),(char)nameOfs);
        drawString(textPtr,(uint16_t)nameOfs,(char)nameOfs);
        (*(uint8_t *)((uint8_t *)&(handle_05.seg))) = (char)name;
        handle_05.ofs = archEntry;
        (*(uint8_t *)((uint8_t *)&(handle_05.seg) + 1)) = (char)((uint)name >> 8);
        stshFree(handle_05);
      }
    }
    else {
      archEntry = ovc39_loadArchiveEntry(foodProdLevel + 0x12);
      name = nameOfs;
      textPtr = ovc39_lordOrLady();
      textPtr = stsprintf(msg,(char *)CONCAT22(archEntry,_SS),
                             (char *)CONCAT22(textPtr,name),(char)nameOfs);
      drawString(textPtr,(uint16_t)nameOfs,(char)nameOfs);
      (*(uint8_t *)((uint8_t *)&(handle_04.seg))) = (char)name;
      handle_04.ofs = archEntry;
      (*(uint8_t *)((uint8_t *)&(handle_04.seg) + 1)) = (char)((uint)name >> 8);
      stshFree(handle_04);
    }
  }
  return;
}


