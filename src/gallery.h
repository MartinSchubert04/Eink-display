#pragma once
#include <FS.h>

#include <vector>

// Imagenes guardadas en la flash, en el formato del panel. Se ordenan por id, que nunca se repite.
namespace gallery {

constexpr char UPLOAD[] = "/upload";  // lo que se esta recibiendo
constexpr char ONCE[] = "/once";      // la ultima que se mostro sin guardar

bool begin();
const std::vector<uint32_t> &ids();
bool has(uint32_t id);
size_t room();                         // cuantas mas entran
uint32_t add(uint32_t id = 0);         // guarda UPLOAD; con id, la devuelve a su lugar. 0 si fallo
bool remove(uint32_t id);
uint32_t after(uint32_t id);           // la que sigue, dando la vuelta; 0 si no hay
String path(uint32_t id);

}  // namespace gallery
