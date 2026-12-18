#pragma once
// EFM8BB2, SFR page 0 unless noted. Do not include an 8051 generic SFR map.
__sfr __at (0x80) P0;
__sfr __at (0x90) P1;
__sfr __at (0xa0) P2;
__sfr __at (0xb0) P3;
__sfr __at (0xa4) P0MDOUT;
__sfr __at (0xa5) P1MDOUT;
__sfr __at (0xa6) P2MDOUT;
__sfr __at (0x9c) P3MDOUT; // page 0x20
__sfr __at (0xf1) P0MDIN;
__sfr __at (0xf2) P1MDIN;
__sfr __at (0xf3) P2MDIN; // page 0x20
__sfr __at (0xf4) P3MDIN; // page 0x20
__sfr __at (0xd4) P0SKIP;
__sfr __at (0xd5) P1SKIP;
__sfr __at (0xcc) P2SKIP; // page 0x20
__sfr __at (0xa7) SFRPAGE;
__sfr __at (0x97) WDTCN;
__sfr __at (0xa9) CLKSEL;
__sfr __at (0xe1) XBR0;
__sfr __at (0xe2) XBR1;
__sfr __at (0xe3) XBR2;
__sfr __at (0x8e) CKCON0;
__sfr __at (0x89) TMOD;
__sfr __at (0x8d) TH1;
__sfr __at (0x8b) TL1;
__sfr __at (0xc8) TMR2CN0;
__sfr __at (0xca) TMR2RLL;
__sfr __at (0xcb) TMR2RLH;
__sfr __at (0xcc) TMR2L;
__sfr __at (0xcd) TMR2H;
__sfr __at (0x98) SCON0;
__sfr __at (0x99) SBUF0;
__sfr __at (0xe8) ADC0CN0;
__sfr __at (0xbc) ADC0CF;
__sfr __at (0xb3) ADC0AC;
__sfr __at (0xbb) ADC0MX;
__sfr __at (0xbe) ADC0H;
__sfr __at (0xbd) ADC0L;
__sfr __at (0xd1) REF0CN;
__sbit __at (0xaf) EA;
__sbit __at (0xad) ET2;
__sbit __at (0xcf) TF2H;
__sbit __at (0x8e) TR1;
__sbit __at (0x99) TI0;
__sbit __at (0x98) RI0;
__sbit __at (0xec) ADBUSY;
__sbit __at (0xed) ADINT;
