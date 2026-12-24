#pragma once

#include "Engine/Vec.hpp"
#include "Sdk/MathF.hpp"         // sine, cosine and the like
#include "types.h"

// The math library of the engine, in the order of the game, and what is used of the C library's. Angles are in degrees unless
// a name says radians.

extern const Vec3 lbl_7FDCA028;         // (0, 0, 0)
extern const Vec3 lbl_7FDCA034;         // (1, 0, 0)
extern const Vec3 lbl_7FDCA040;         // (0, 1, 0)
extern const Vec3 lbl_7FDCA04C;         // (0, 0, 1)
extern const Vec3 lbl_7FDCA058;         // (0, -1, 0)
extern const Vec3 lbl_7FDCA064;         // (0, 0, -1)

f32 fn_7FC8DCF4(f32 x);                                             // the angle with this sine
f32 fn_7FC8DE10(f32 x);                                             // the angle with this cosine
f32 CameraHFovAtan(f32 x);                                          // the angle with this tangent; x is held between -1 and 1
void fn_7FC8DE84(Vec3* radians);                                    // each becomes its sine, quickly
void fn_7FC8E070(Vec3* sines, Vec3* cosines, f32 x, f32 y, f32 z);  // of radians
f32 fn_7FC8E3E8(f32 radians, f32* cosine);                          // -> the sine
f32 fn_7FC8E518(f32* cosine, f32 radians);                          // the same, more exactly
f32 fn_7FC8E6BC(f32 radians);                                       // sine
f32 fn_7FC8E78C(f32 radians);                                       // cosine
f32 fn_7FC8E860(f32 radians);                                       // sine, quickly
f32 fn_7FC8E90C(f32 x, f32 y);                                      // x modulo y
f32 fn_7FC8E954(f32 x);                                             // square root
f32 fn_7FC8E9A8(f32 x);                                             // what is left without the whole number

// Rotations, as quaternions
void fn_7FC8E9E0(Vec3* out, const Vec3* v, const Vec4* rotation);   // turns v
Vec4* fn_7FC8EAD4(Vec4* out, const Vec3* axis, f32 degrees);        // a turn around the axis
Vec4* fn_7FC8EBB0(Vec4* out, const Vec3* axis, f32 radians);        // the same
Vec4* fn_7FC8EC8C(Vec4* out, const Vec3* axis, f32 degrees);        // the same two for an axis 1 long
Vec4* fn_7FC8ED48(Vec4* out, const Vec3* axis, f32 radians);
void fn_7FC8EE04(Vec4* out, const Vec4* a, const Vec4* b);          // a * b
Vec4* fn_7FC8EE7C(Vec4* out, const Vec4* a, const Vec4* b);         // a * b, 1 long
void fn_7FC8EF18(Vec4* out, const Vec4* a, const Vec4* b, f32 part);        // between the two, as it comes out
Vec4* fn_7FC8F0C4(Vec4* out, const Vec4* a, const Vec4* b, f32 part);       // between the two, 1 long; part from 0 to 1
Vec4* fn_7FC8F184(Vec4* rotation, const Mtx34* m);                  // of a matrix
void fn_7FC8F304(Mtx34* m, const Vec4* rotation);                   // and back
Vec4* fn_7FC8F428(Vec4* out, const Vec3* from, const Vec3* to);     // the turn from one direction to the other
f32 fn_7FC8F59C(Vec3* axis, const Vec4* rotation);                  // -> the radians around the axis

void fn_7FC8F658(Vec3* out, const Vec3* normal, const Vec3* v);     // v thrown back from a surface
void fn_7FC8F6BC(Vec3* out, const Vec3* point, const Vec3* normal, const Vec3* origin);     // onto the plane through origin
Vec3* fn_7FC8F7C4(Vec3* out, const Vec3* v, const Vec3* axis);      // v without its part along the axis, which is 1 long
Vec3* fn_7FC8F8B4(Vec3* out, const Vec3* a, const Vec3* b);         // cross product, 1 long
s32 fn_7FC8F94C(f32 x);                                             // rounds down
s32 fn_7FC8F974(f32 x);                                             // rounds up
bool fn_7FC8F99C(f32 a, f32 b, f32 tolerance);                      // whether they are that close
bool fn_7FC8F9C0(f32 x);                                            // whether it is infinite
void fn_7FC8F9F0(Vec3* out, const Mtx34* m, const Vec3* v);         // m * v: moves a point
void fn_7FC8FA44(Vec3* out, const Mtx34* a, const Mtx34* b, const Vec3* v);     // a * (b * v)
void fn_7FC8FAD4(Vec3* out, const Mtx34* m, const Vec3* v, s32 count);          // m * v, for several
void fn_7FC8FBEC(Vec3* out, const Mtx34* m, const Vec3* v);         // the same without the translation: turns a direction
Vec3* fn_7FC8FC40(Vec3* out, const Vec3* a, const Vec3* b);         // cross product

// Matrices
void fn_7FC8FC80(Mtx34* m);                                         // identity
void fn_7FC8FCBC(const Mtx34* m, Vec3* x, Vec3* y, Vec3* z);        // its columns
void fn_7FC8FD08(Mtx34* m, const Vec3* x, const Vec3* y, const Vec3* z);    // from its rows
void fn_7FC8FD64(Mtx34* m, const Vec3* v, s32 column);              // sets one
void fn_7FC8FD88(Mtx34* m, const Vec3* x, const Vec3* y, const Vec3* z);    // from its columns, without translation
void fn_7FC8FDE4(Mtx34* m, const Vec3* x, const Vec3* y, const Vec3* z, const Vec3* pos);       // from its columns
void fn_7FC8FE48(Mtx34* m, const Vec3* scale);                        // a scale for each axis
void fn_7FC8FE8C(Mtx34* m, f32 x, f32 y, f32 z);                    // the same with its parts
void fn_7FC8FEC4(Mtx34* m, f32 scale);                              // a scale
void fn_7FC8FEFC(Mtx34* m, const Vec3* move);                       // a move
void fn_7FC8FF44(Mtx34* m, f32 x, f32 y, f32 z);                    // the same with its parts
Mtx34* fn_7FC8FF80(Mtx34* m, f32 degrees);                          // a turn about x
Mtx34* fn_7FC90014(Mtx34* m, f32 degrees);                          // a turn about y
Mtx34* fn_7FC900A8(Mtx34* m, f32 degrees);                          // a turn about z
Mtx34* fn_7FC9013C(Mtx34* m, f32 radians);                          // a turn about x
Mtx34* fn_7FC901CC(Mtx34* m, f32 radians);                          // a turn about y
Mtx34* fn_7FC9025C(Mtx34* out, const Mtx34* m);                     // the inverse
void fn_7FC904DC(Mtx34* out, const Mtx34* m);                       // the inverse, another way
void fn_7FC90610(Mtx34* out, const Mtx34* a, const Mtx34* b);       // a * b
void fn_7FC906DC(Mtx34* m, const Vec3* scale);                      // m = a scale for each axis * m
void fn_7FC90730(Mtx34* m, f32 x, f32 y, f32 z);                    // the same with its parts
void fn_7FC907C8(Mtx34* m, const Vec3* move);                       // m = a move * m
void fn_7FC9077C(Mtx34* m, f32 scale);                              // scales all of it
void fn_7FC907F8(Mtx34* m, f32 x, f32 y, f32 z);                    // the same with its parts
void fn_7FC90820(Mtx34* m, f32 degrees);                            // m = a turn about x * m
void fn_7FC908C0(Mtx34* m, f32 degrees);                            // m = a turn about y * m
void fn_7FC90960(Mtx34* m, f32 degrees);                            // m = a turn about z * m
void fn_7FC90A00(Mtx34* m, f32 radians);                            // m = a turn about y * m
void fn_7FC90BA4(Mtx34* m, const Vec3* eye, const Vec3* up, const Vec3* at);        // the view from eye to at
void fn_7FC90F54(Vec3* out, s32 column, const Mtx34* m);            // one of its columns
void fn_7FC90F78(Vec3* out, const Mtx34* m);                        // its last column
bool fn_7FC9116C(Mtx44* out, const Mtx44* m);                       // the inverse; false if there is none

f32 fn_7FC90A9C(const Vec3* v);                                     // length
f32 fn_7FC90B08(const Vec3* a, const Vec3* b);                      // distance
void fn_7FC90B50(Vec3* out, const Vec3* a, const Vec3* b, f32 part);        // a * part + b * (1 - part)
void fn_7FC90D24(Vec3* v);                                          // makes it 1 long, about: with an estimate
f32 fn_7FC90D50(Vec3* v);                                           // makes it 1 long, returns the length it had
Vec3* fn_7FC90DB8(Vec3* out, const Vec3* v);                        // like fn_7FC90D24, into out
f32 fn_7FC90DE4(Vec3* out, const Vec3* v);                          // the same into out
Vec3* fn_7FC90E7C(Vec3* out, const Vec3* v);                        // some direction at a right angle to v
Vec3* fn_7FC90F94(Vec3* out, const Vec3* v, const Vec3* axis, f32 degrees);     // turns v
