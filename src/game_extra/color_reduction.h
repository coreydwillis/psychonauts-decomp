// Reduces a picture to 256 colors: Init, Learn, Finish, WritePalette, BuildColorIndex and then
// FindColor for every point. A picture is three bytes per point.
#ifndef COLOR_REDUCTION_H
#define COLOR_REDUCTION_H

void InitColorReduction(unsigned char *picture, int length, int sampleStep);    // 0x00689b50
void LearnColors();                             // 0x0068a410
void FinishColors();                            // 0x00689bf0
void WritePalette(unsigned char *palette);      // 0x00689c80
void BuildColorIndex();                         // 0x00689ce0
int FindColor(int b, int g, int r);   // 0x00689ea0

#endif
