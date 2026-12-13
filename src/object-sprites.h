#ifndef OBJECT_SPRITES_H
#define OBJECT_SPRITES_H
#include <FL/Fl_RGB_Image.H>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include <array>
class Object_Sprites {
    struct Sprite { std::string path, palette; int tiles=4; };
    std::string root_;
    std::map<std::string,Sprite> sprites_, icons_, berries_;
    std::map<std::string,std::array<unsigned char,12>> palettes_;
    std::map<std::string,std::unique_ptr<Fl_RGB_Image>> cache_;
public:
    void load(const std::string &root);
    Fl_RGB_Image *image(const std::vector<std::string> &args,int time,int size);
};
#endif
