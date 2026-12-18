module;
#include <raylib.h>
export module renderer;

import std;
import rigidBody;
import CONSTANTS;

export class BodyRenderer {
public:
  void load() {
    Image img = GenImageColor(texSize, texSize, BLANK);
    ImageDrawCircle(&img, texSize / 2, texSize / 2, texSize / 2 - 1, WHITE);
    tex = LoadTextureFromImage(img);
    UnloadImage(img);
    GenTextureMipmaps(&tex);
    SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
  }

  void unload() {
    UnloadTexture(tex);
  }

  void draw(const World &w) const {
    constexpr Rectangle src{0.f, 0.f, static_cast<float>(texSize), static_cast<float>(texSize)};
    for (std::size_t i = 0; i < w.size(); ++i) {
      //! stupid ass raylib uses top left as 0,0 and +x is right, +y is DOWN
      const Rectangle dst{w.posX[i] - RADIUS, w.posY[i] - RADIUS, 2.f * RADIUS, 2.f * RADIUS};
      DrawTexturePro(tex, src, dst, {0.f, 0.f}, 0.f, SKYBLUE); //, palette[w.colorIdx[i]]);
    }
  }

private:
  static constexpr int texSize = 64;
  static constexpr std::array<Color, 21> palette{DARKGRAY,  MAROON, ORANGE, DARKGREEN, DARKBLUE, DARKPURPLE, DARKBROWN,
                                                 GRAY,      RED,    GOLD,   LIME,      BLUE,     VIOLET,     BROWN,
                                                 LIGHTGRAY, PINK,   YELLOW, GREEN,     SKYBLUE,  PURPLE,     BEIGE};
  Texture2D tex{};
};
