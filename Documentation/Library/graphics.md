# graphics

`graphics` draws into a [window](windows.md): shapes, paths, gradients, images, textures, sprites and text, with transforms, clipping, cameras, blend modes and off-screen render targets; 3D meshes, models, materials and lighting; and tilemaps. The `Renderer` picks the best backend it can (Vulkan, OpenGL or software) and falls back on its own. It's Fizmo's `fizmo::graphics`.

```walnut
import module.graphics
```

Everything is in the namespace `std::graphics`. It uses [`Color`](colors.md), [`Image`](images.md), [`Window`](windows.md) and [`TextStyle`](typography.md), which it also makes available as `std::graphics::Color` and so on.

## A first example

```walnut
import module.graphics
import module.colors
import module.io

using std::graphics::Renderer;
using std::graphics::Paint;
using std::graphics::Point;
using std::colors::Color;

function main() -> int {
    std::windows::Window: win = std::windows::Window::open("Shapes", 320, 240);
    Renderer: r = Renderer::make(win);
    std::typography::TextStyle: style = std::typography::TextStyle::make(20.0, std::colors::predefined::white);
    while (win.poll()) {
        r.begin_frame();
        r.clear(std::colors::predefined::midnight_blue);
        r.fill_rect(20, 20, 100, 60, std::colors::predefined::tomato);
        r.draw_circle(220, 70, 40, Paint::fill_and_stroke(std::colors::predefined::gold, std::colors::predefined::white, 3));
        std::collections::Vector<Point>: tri = {Point(40, 200), Point(140, 200), Point(90, 120)};
        r.draw_polygon(tri, Paint::fill(std::colors::predefined::lime_green));
        r.draw_text(170, 180, "Walnut", style);
        r.present();
        std::images::Image: shot = r.capture();
        std::io::println(shot.width(), "x", shot.height(), " ", shot.pixel(30, 30), " ", shot.pixel(220, 70));
        win.close();
    }
    return 0;
} end function main
```

This prints `320x240 rgb(255, 99, 71) rgb(255, 215, 0)`: the tomato rectangle and the gold circle, read back from the frame it showed. A real program keeps looping until the window is closed; [`game`](game.md) has a ready-made loop.

## The renderer

| Written | Does |
|---|---|
| `Renderer::make(window)`, `Renderer::make(window, backend, vsync = false)` | Starts drawing into a window. `Backend` is `best` (the default), `gpu`, `software`, `vulkan` or `opengl`. Throws a [`graphics_error`](#errors) when the window isn't open |
| `begin_frame()`, `present()` | Start and finish a frame; `present()` shows it |
| `clear(color = black)` | Fills the frame with one color |
| `capture()` | The last frame shown by `present()`, as an `Image`. The software backend can't read frames back, so there it gives an empty image |
| `backend_name()`, `is_gpu()`, `is_ready()` | Which backend it's using, and whether it can draw |
| `set_vsync(on)`, `vsync()` | Waiting for the display before showing a frame |
| `width()`, `height()` | The size of the area being drawn |
| `frame_ms()` | How long the last frame took |

A frame is drawn between `begin_frame()` and `present()`. Everything drawn while the window is closed is ignored.

## Paint

`Paint` says how a shape is filled and outlined:

| Written | Gives |
|---|---|
| `Paint::fill(color)` | A solid fill |
| `Paint::stroke(color, width = 1.0)` | An outline only |
| `Paint::fill_and_stroke(fill, stroke, width = 1.0)` | Both |
| `Paint::gradient(gradient)` | A fill with a `Gradient` |

It can be changed afterwards with `set_fill_color`, `set_stroke(color, width)`, `set_style(PaintStyle::fill / stroke / fill_and_stroke)`, `set_line_cap(LineCap::flat / round / square)`, `set_line_join(LineJoin::miter / round / bevel)`, `set_opacity`, `set_origin(Origin::...)` (which point of a rectangle `x` and `y` give, `top_left` by default) and `set_stroke_gradient`. `set_angles(start, end)` limits circles and ellipses to an arc, in degrees.

A `Gradient` is made with `Gradient::linear(x0, y0, x1, y1)` or `Gradient::radial(cx, cy, radius)`, either with two more color arguments for the ends or with `add_stop(position, color)` calls. `set_spread(Spread::pad / tile / mirror)` says what happens past the ends, `set_focal(x, y)` moves a radial gradient's focus, and `color_at(t)` samples it.

## Drawing shapes

Coordinates are in pixels from the top-left corner, as floats (whole numbers work too).

| Method | Draws |
|---|---|
| `draw_pixel(x, y, color)` | One pixel |
| `draw_line(x1, y1, x2, y2, paint)`, `draw_line(x1, y1, x2, y2, color, width = 1.0)` | A line |
| `draw_rect(x, y, w, h, paint)`, `fill_rect(x, y, w, h, color)`, `stroke_rect(x, y, w, h, color, width = 1.0)` | A rectangle |
| `draw_rounded_rect(x, y, w, h, radius, paint)` | A rectangle with round corners |
| `draw_circle(cx, cy, radius, paint)`, `fill_circle(cx, cy, radius, color)`, `stroke_circle(cx, cy, radius, color, width = 1.0)` | A circle |
| `draw_ellipse(cx, cy, rx, ry, paint)`, `draw_arc(cx, cy, rx, ry, paint)` | An ellipse, or part of one (set the angles on the paint) |
| `draw_triangle(x1, y1, x2, y2, x3, y3, paint)` | A triangle |
| `draw_polygon(points, paint)`, `draw_polyline(points, paint, closed = false)` | A shape through a `Vector<Point>` |
| `draw_path(path, paint)` | A `Path` |

`Point` is a struct with `x` and `y`, and `+`, `-` and `*`.

A `Path` is built with `move_to`, `line_to`, `quad_to`, `cubic_to`, `arc_to(cx, cy, rx, ry, start_degrees, sweep_degrees)` and `close`, or made whole with `Path::circle`, `Path::ellipse` or `Path::rounded_rect`.

## Images, textures and sprites

| Method | Draws |
|---|---|
| `draw_image(image, x, y)`, `draw_image(image, x, y, w, h)` | An [`Image`](images.md), at its own size or stretched |
| `draw_texture(texture, x, y, opacity = 1.0)`, `draw_texture(texture, x, y, w, h, opacity = 1.0)` | A `Texture` |
| `draw_texture_part(texture, x, y, w, h, sx, sy, sw, sh, tint = white, opacity = 1.0)` | Part of a texture (a tile from a sheet, say), tinted |
| `draw_sprite(sprite)` | A `Sprite` |

A `Texture` is an image prepared for drawing over and over, which is faster than drawing the `Image` each frame. Make one with `Texture::from_image(image, filter = Filter::nearest, wrap = Wrap::clamp)` or `Texture::load(path, ...)`. `Filter::bilinear` smooths it when it's scaled.

**Texture roles.** Colours in a picture are stored in sRGB, but normal, roughness, metal, occlusion and ORM maps hold plain numbers and have to be read as linear data, or bumps and shine come out wrong. `Texture::load` and `Texture::from_image` make sRGB textures, so for a 3D map use `Texture::load_as(path, role, filter = Filter::bilinear, wrap = Wrap::tile)` or `Texture::from_image_as(image, role, ...)`, which also turn on mipmaps. The role is `"color"`, `"emissive"` (both sRGB), `"normal"`, `"roughness"`, `"metallic"`, `"occlusion"`, `"orm"`, `"opacity"` or `"data"` (all linear). On any texture, `set_role(role)`, `set_color_space("srgb" or "linear")`, `color_space()`, `set_mipmaps(on)` and `mipmaps()` change and read it. A material keeps its own copy of each texture it's given, so set the role first.

A `Sprite` is a texture with a position, rotation, scale and more, for things that move. `Sprite(texture)` or `Sprite::at(texture, x, y)` makes one. Its methods are:

- **Position:** `set_position`, `move`, `move_forward(forward, sideways)`, `x`, `y`.
- **Rotation:** `set_rotation`, `rotate` and `look_at(x, y)`, all in degrees.
- **Size:** `set_scale(s)` or `set_scale(sx, sy)`, `set_size(w, h)`, `fit_size(w, h)`, `width`, `height`.
- **Appearance:** `set_flip(horizontal, vertical)`, `set_origin(Origin::...)`, `set_pivot(nx, ny)`, `set_opacity`, `set_visible`, `set_tint(color)`, `set_blend_mode`, `set_z_order`.
- **Sprite sheets:** `set_source_rect(x, y, w, h)` and `set_frame(index, frame_width, frame_height, columns = 0)`.
- **Hit testing:** `contains(x, y)` and `overlaps(other)`.

## Text

| Method | Does |
|---|---|
| `draw_text(x, y, text, style)` | Draws a line of text with a [`TextStyle`](typography.md); `(x, y)` is the top-left corner |
| `draw_text(x, y, w, h, text, style)` | Draws text wrapped and aligned inside a box |
| `measure_text(text, style, max_width = 0)` | A `TextMetrics` with the size it would take, wrapped at `max_width` when that's above 0 |
| `load_font(file)` | Makes a font file (`.ttf`, `.otf`) available by its name |

## Transforms, clipping and cameras

| Method | Does |
|---|---|
| `translate(dx, dy)`, `rotate(degrees)`, `scale(sx, sy)`, `scale(s)` | Changes how later drawing is placed |
| `push()`, `pop()`, `reset_transform()` | Saves and restores the transform |
| `set_clip(x, y, w, h)`, `reset_clip()` | Limits drawing to a rectangle |
| `set_blend_mode(mode)`, `blend_mode()` | `BlendMode::normal`, `add`, `multiply` or `screen` |
| `begin_camera(camera)`, `end_camera()` | Draws a 2D world through a `Camera` |

`Camera` is a struct with `x` and `y` (the world point at the center of the view), `zoom` and `rotation`, and the methods `move(dx, dy)` and `zoom_by(factor)`.

## Render targets

A `RenderTarget` is an off-screen picture to draw into, for effects, minimaps or caching. Make one with `RenderTarget::make(width, height, filter = Filter::bilinear)`. Render targets need a GPU backend (Vulkan or OpenGL); on the software backend `begin_target` throws a `graphics_error`.

| Method | Does |
|---|---|
| `begin_target(target)`, `begin_target(target, clear_color)` | Sends drawing into the target, clearing it first if a color is given |
| `end_target()` | Goes back to the window |
| `draw_target(target, x, y, opacity = 1.0)`, `draw_target(target, x, y, w, h, opacity = 1.0)` | Draws the target like an image |
| `read_target(target)` | The target's picture as an `Image` |

## 3D

Between `begin_3d(camera)` and `end_3d()`, a frame draws in 3D: meshes, models loaded from files, lines and boxes, lit by a light or a full `Lighting` setup. 2D drawing before and after works as usual, so a 3D scene can have a 2D overlay.

```walnut
import module.graphics
import module.colors
import module.io

using std::graphics::Renderer;
using std::graphics::Camera3D;
using std::graphics::Mesh;
using std::graphics::Transform3D;
using std::graphics::Vec3;

function main() -> int {
    std::windows::Window: win = std::windows::Window::open("3D", 400, 300);
    Renderer: r = Renderer::make(win);
    Camera3D: cam = Camera3D::at(0.0, 2.0, 6.0);
    cam.look_at(Vec3(0.0, 0.0, 0.0));
    Mesh: cube = Mesh::cube(1.5, std::colors::predefined::tomato);
    Mesh: floor = Mesh::plane(10.0, 10.0, std::colors::predefined::gray);
    if (win.poll()) then {
        r.begin_frame();
        r.clear(std::colors::predefined::midnight_blue);
        r.begin_3d(cam);
        r.set_light(Vec3(-0.4, -1.0, -0.6));
        r.draw_mesh(floor, Transform3D::at(0.0, -1.0, 0.0));
        r.draw_mesh(cube, Transform3D::at(0.0, 0.0, 0.0).rotated(0.0, 30.0, 0.0));
        r.end_3d();
        r.present();
    }
    std::graphics::ScreenPoint: p = cam.to_screen(Vec3(0.0, 0.0, 0.0));
    std::io::println(cube.triangle_count(), " triangles; the origin is at ", p.x, ", ", p.y);
    return 0;
} end function main
```

This prints `12 triangles; the origin is at 200, 150`.

**Vectors and transforms.** `Vec3` is a struct with `x`, `y` and `z`, `+`, `-`, `*`, `dot`, `cross`, `length` and `normalized`. `Transform3D` places a mesh or model: a `position`, a `rotation` (degrees around x, y and z) and a `scale`. `Transform3D::at(x, y, z)` makes one, and `.rotated(rx, ry, rz)` and `.scaled(k)` give changed copies.

**Camera3D.** `Camera3D::at(x, y, z, fov_degrees = 60.0)` makes a perspective camera. It has:

- **Position:** `set_position`, `position`, `move`, `move_local(right, up, forward)` and `move_flat(forward, right, up)`, which moves without changing height, for walking.
- **Aim:** `set_rotation(yaw, pitch, roll)`, `turn(dyaw, dpitch)` for mouse look, `look_at(point)`, `set_pitch_limit`, and `forward()`, `right()` and `up()` to read where it points.
- **Projection:** `set_perspective(fov, near, far)` and `set_orthographic(height, near, far)`.
- **Screen tests:** `to_screen(point)` gives a `ScreenPoint` with `x`, `y`, `depth`, `in_front` and `on_screen`. `visible_point` and `visible_sphere` test against the view. `begin_3d` sets the camera's viewport to the window, and `set_viewport(width, height)` sets it by hand.

**Mesh.** Ready-made shapes are `Mesh::cube(size, color)`, `Mesh::box(w, h, d, color)`, `Mesh::plane(w, d, color, divisions = 1)`, `Mesh::sphere(radius, color)` (or with `segments` and `rings`) and `Mesh::cylinder(radius, height, color, segments = 32)`. A custom mesh starts empty with `Mesh()`:

- `add_vertex(position, normal, color)` or `add_vertex(position, normal, color, u, v)` adds a vertex and gives its number.
- `add_triangle(a, b, c)` and `add_quad(a, b, c, d)` join vertices by number.
- `vertex_count()`, `triangle_count()`, `empty()` and `clear()` work as usual.

**Material.** A material says how a surface is shaded:

- **Presets:** `Material::make(preset)` takes a `MaterialPreset`: `plain`, `double_sided`, `transparent`, `unlit`, `metal`, `polished_metal`, `brushed_metal`, `plastic`, `glossy_plastic`, `rubber`, `wood`, `stone`, `ceramic` or `fabric`.
- **Other ways to make one:** `Material::glowing(color, strength)`, `Material::physical(metallic, roughness)` and `Material::textured(texture)`.
- **Setters:** `set_texture`, `set_cull(Cull::back / none / front)`, `set_blend(Blend::opaque / alpha / additive)`, `set_lit`, `set_depth(test, write)`, `set_shadow(Shadow::cast / no_shadow / cast_only)`, `set_fog`, `set_pbr(metallic, roughness)`, `set_emissive(color, strength)` and `set_occlusion`.
- **Reflections:** `set_reflectivity(amount)` from 0 to 1, where 1 is a mirror and lower values look polished or wet (scaled by roughness). `reflectivity()` reads it.
- **Maps:** each one keeps the texture alive for as long as the material needs it.
  - `set_normal_map(texture, strength = 1.0)` adds surface detail. Load it with the `"normal"` role.
  - `set_orm_map(texture, has_occlusion = true)` reads occlusion from red, roughness from green and metal from blue. Pass `false` when the red channel isn't occlusion.
  - `set_emissive_map(texture)` makes parts glow. If the material wasn't glowing yet, the glow becomes white at strength 1, so `set_emissive` tints and scales it.
  - `set_opacity_map(texture)`, and `set_alpha_cutoff(cutoff)` from 0 to 1, which drops pixels whose alpha is below it (leaves and fences).
  - `has_normal_map()`, `has_orm_map()`, `has_emissive_map()`, `has_opacity_map()` and `clear_maps()` (which keeps the colour texture).
- **Texture placement:** `set_tiling(u, v)` repeats the textures, `set_offset(u, v)` slides them and `set_uv_rotation(degrees)` turns them. `set_triplanar(on, scale = 1.0)` maps the textures from the three axes instead of the mesh's own coordinates, for terrain and rocks with no UVs, and `set_triplanar_sharpness(sharpness)` (4 by default) sets how hard the blend between axes is.

**Drawing in 3D:**

| Method | Draws |
|---|---|
| `draw_mesh(mesh)`, `draw_mesh(mesh, material)`, `draw_mesh(mesh, transform, material = Material())` | A mesh |
| `draw_model(model, transform = Transform3D())` | A loaded `Model`, or an `Animator` playing one |
| `draw_line_3d(a, b, color, width = 1.0, depth_test = true)` | A line between two points |
| `draw_box_3d(low, high, color, width = 1.0, depth_test = true)` | The edges of a box |
| `set_light(direction)`, `set_light(direction, ambient, diffuse)` | A simple sun light |
| `set_lighting(lighting)` | A full `Lighting` setup |

**Lighting.** `Lighting::make(preset)` takes a `LightingPreset`: `off`, `daylight`, `golden_hour`, `overcast`, `night`, `indoor` or `studio`.

- **Sun and sky:** `set_sun(direction, color, intensity)`, `set_sky(color, intensity)` and `set_ambient`.
- **Effects:** `set_shadows(on)`, `set_atmosphere(on)` and `set_exposure`.
- **Shadow tuning:** `set_shadow_distance(meters)` is how far real shadows reach (past it, use blob shadows from `Visibility`), `set_shadow_resolution(pixels)`, `set_soft_shadows(on)` and `set_layered_shadows(on)`. Layered shadows are on by default: things that haven't moved for a few frames are drawn once into a cached layer, and each frame only the moving casters are drawn on top of a copy of it.
- **Quality presets:** `Lighting::quality("low" | "medium" | "high" | "ultra")` builds lighting the way Voxelspire's presets do: soft sun shadows and capsule shadows from Medium, tone mapping with a little extra saturation and a sky glow and distance fog; High adds point-light shadows, light shafts, volumetric light and screen-space reflections; Ultra sharpens and widens the shadows and thickens the light. Fine-tune with `set_light_shafts(on)`, `set_volumetric_light(on, density)`, `set_point_shadows(on)`, `set_screen_reflections(on)`, `set_fog(density, start)`, `set_saturation(s)` and `set_max_light(brightest)`.
- **Ambient occlusion:** `set_ambient_occlusion(on, radius, strength)` darkens corners, creases and the ground under things (screen-space, half resolution, only the sky/ambient light). The quality presets turn it on from Medium.
- **Capsule shadows:** cheap soft shadows for characters: `add_capsule_shadow(start, finish, radius)` (gives its index), `move_capsule_shadow(index, start, finish)` each frame, `clear_capsule_shadows()`.
- **Point lights:** up to 64, with `add_point_light(position, color)` or `add_point_light(position, color, intensity, radius)`. It gives the light's number, which `move_point_light(number, position)` uses; `clear_point_lights()` removes them all.
- **Point light spread:** `set_point_light_falloff(number, spread, spill = 0.35, reference_distance = 0.0)`. A `"blob"` light (the default) is a compact pool that fades out by its radius. A `"natural"` light fades with the square of the distance, at full strength at `reference_distance` and smoothly gone by the radius, so it keeps lighting a whole room. `spill`, from 0 to 4, wraps light onto surfaces facing slightly away, which looks like light bouncing off nearby walls. A `reference_distance` of 0 leaves it as it was (1 metre to begin with). `point_light_falloff(number)`, `point_light_spill(number)` and `point_light_reference(number)` read them back.

**Terrain-style blending.** A material can blend up to 8 textures by a weight texture (a splat map): `set_layer(index, texture, tiling = 1.0, tint)` sets a layer (tiling is how many times it repeats across the mesh's UVs), `set_layer_normal_map(index, normal)` gives it bumps, `set_splat_map(weights)` holds the weights of layers 0 to 3 in red, green, blue and alpha (sampled with the mesh's UVs), `set_second_splat_map(weights)` those of 4 to 7. Layers blend by height (the texture's brightness) for natural edges, `set_height_blend(depth)` sets how deep that is, and `set_splat_triplanar(on)` keeps cliffs from stretching. `clear_layers()` removes them. `set_soft(on, distance, near_fade)` fades a see-through material where it meets the scene behind it (smoke, fog cards, glows).

**Models.** `Model::load(path, scale = 1.0, z_up = true)` reads a glTF (`.gltf`, `.glb`), FBX (`.fbx`, binary or ASCII, version 7 from 2011 on, with skeletons and animations) or OBJ file, with its materials and textures, and throws a `graphics_error` when it can't. `vertex_count()`, `bounds_min()`, `bounds_max()` and `find_animation(name)` describe it.

An `Animator(model)` plays a model's animations:

- **Playing:** `play(name)` or `play(index)`, with `loop`, `fade_seconds` and `speed` as optional extra arguments. `stop()` ends it.
- **Each frame:** call `update(dt)`, then draw it with `draw_model`.
- **Reading and changing:** `time()`, `duration()`, `finished()`, `set_speed()` and `set_time()`.

**Visibility.** A `Visibility` decides what's worth drawing each frame. Give it each object's box with `add(x0, y0, z0, x1, y1, z1)` (or `add(..., occluder, caster)`), which gives the object's number. Call `update(number, ...)` when the box moves and `remove(number)` when it's gone. Each frame, `cull(camera)` works out:

- **Hidden objects:** outside the camera's view, past `set_max_distance(meters)`, smaller than `set_min_pixels(pixels)` on screen, or behind an occluder. Occluders are objects added with `occluder = true` whose box is solid, like walls and buildings. They're drawn into a small depth buffer, and anything fully behind them is hidden. `set_occlusion(false)` turns that last test off.
- **Level of detail:** `set_lods(number, first, second, third)` gives the distances where an object switches to its next level, and `lod(number)` gives the level to draw (0 is the most detailed). A little slack stops it flickering between two levels at an edge.
- **Shadow level:** `set_shadow_distances(real, blob)`. Then `shadow(number)` is 0 for a real shadow, 1 for a blob and 2 for none. The blobs to draw are `blob_count()`, with `blob_x(i)`, `blob_y(i)`, `blob_z(i)`, `blob_radius(i)` and `blob_opacity(i)`.

`visible(number)`, `occluded(number)`, `visible_count()`, `occluded_count()` and `culled_count()` report the result. `set_always(number, true)` keeps an object drawn whatever the tests say. `set_up_axis(0, 1 or 2)` says which way is up for blobs.

**LodGrid.** A `LodGrid` is a quadtree of ground tiles that are fine near the camera and coarse far away, the way terrain and voxel worlds stream their chunks.

- **Setting up:** `setup(world_size, base_distance, levels, up_axis)` and `set_origin(x, y, z)`.
- **Each frame:** `update(x, y, z)` with the camera's position. It's `true` when the tile set changed.
- **Reading tiles:** `tile_count()`, then `tile_x/y/z(i)`, `tile_size(i)`, `tile_level(i)` and `tile_key(i)`.
- **Changes:** `added_count()` with `added_key(i)`, and `removed_count()` with `removed_key(i)`, so you only build or free the tiles that changed. `level_at(x, y, z)` gives the tile level under a point.

**Particles.** `Particles` is Fizmo's particle system: emitters with budgets, distance detail levels, culling, threads and pooled one-shot effects. `Particles()` holds up to 100,000 particles and `Particles(budget)` sets the limit.

```walnut
std::graphics::Particles: fx;
fx.add_ground(0.0);
long int: torch = fx.add_emitter("fire");
fx.set_position(torch, 2.0, 0.0, -4.0);
long int: boom = fx.add_effect("explosion");
while (win.poll()) {
    fx.step(1.0 / 60.0, camera);
    r.begin_frame();
    r.begin_3d(camera);
    fx.draw(r);
    r.end_3d();
    r.present();
}
```

- **Emitters:** `add_emitter(preset)`, `add_emitter(preset, dimension)` or `add_emitter(preset, dimension, pixels_per_unit)` gives the emitter's number. The presets are `sparks`, `smoke`, `fire`, `explosion`, `dust`, `rain`, `snow`, `magic`, `debris`, `bubbles`, `steam`, `embers` and `impact`. The dimension is `"3d"` (metres, y up, the default) or `"2d"` (pixels, y down, 50 pixels to the metre unless given).
- **Settings:** `settings_text(emitter)` gives every setting as `key: value` lines, and `add_emitter_text(text)` makes an emitter from that text (keys left out keep their defaults). `set_setting(emitter, key, value)` changes one, like `set_setting(torch, "rate", "200")` or `set_setting(torch, "color", "1, 0.5, 0.2, 1")`, and `setting(emitter, key)` reads one. The keys are Fizmo's `EmitterSettings` fields, such as `rate`, `lifetime`, `speed`, `size`, `color`, `gravity_scale`, `drag`, `shape`, `blend` and `collide`. Soft particles fade where they meet walls and floors instead of cutting a hard line: `set_setting(smoke, "soft", "true")` and `set_setting(smoke, "soft_distance", "0.6")` (metres); `near_fade` fades them as they reach the camera, and `pivot_x` / `pivot_y` move the quad's anchor (0.36 makes flames rise from their base).
- **Placing:** `set_position(emitter, x, y, z)` (or `x, y` in 2D, or a `Vec3`) leaves a trail between the old and new place, and `teleport(emitter, x, y, z)` doesn't. `set_direction(emitter, x, y, z)` turns the emission axis that way, `set_orientation(emitter, forward..., up...)` sets both axes, and `set_angle(emitter, degrees)` turns a 2D emitter. `set_velocity(emitter, x, y, z)` is the speed handed on to particles that inherit it; `clear_velocity(emitter)` goes back to measuring it from movement.
- **Playing:** `play`, `stop` (live particles finish), `pause(emitter, on)`, `restart`, `burst(emitter, count)` (gives how many fit), `clear(emitter)`, `remove(emitter)`, `exists`, `playing` and `finished`.
- **Counting:** `count(emitter)` (with its sub-emitters), `count()` for everything, `emitter_count()`, `spawned()` and `limited()` (spawns the budget refused in the last step), and `step_ms()`.
- **One-shot effects:** `add_effect(preset, dimension = "3d", pixels_per_unit = 50.0)` or `add_effect_text(text)` gives an effect number. `spawn(effect, x, y, z)` and `spawn_2d(effect, x, y, angle = 0.0)` fire one off, reusing finished ones so nothing is allocated.
- **Colliders:** `add_ground(height)`, `add_plane(normal..., point...)`, `add_box(x0, y0, z0, x1, y1, z1)`, `add_sphere(x, y, z, radius)` and `clear_colliders()`. Emitters with `collide: true` bounce off them.
- **Speed:** `set_budget(count)`, `set_threads(count)` (0 uses every core) and `set_origin(x, y, z)` for large worlds.
- **Texture:** `set_texture(emitter, texture)`; without one, particles are soft round dots.
- **Each frame (3D):** `step(seconds, camera)` updates everything and culls what the camera can't see, and `draw(renderer)` draws with the camera from the last step (or `draw(renderer, camera)` with another one), between `begin_3d` and `end_3d`. `step(seconds)` updates without culling.
- **Each frame (2D):** `step_2d(seconds, x0, y0, x1, y1)` with the visible rectangle, then `draw_2d(renderer)`, which follows the current 2D camera. Keep 2D and 3D emitters in separate `Particles`, because each step culls against one view.

Both `draw` methods give how many particles they drew.

## Tilemaps

A `TileMap` is a grid of tiles drawn from tile sheets, with layers, solid tiles for collision, and animated tiles. It can also load maps saved as JSON by the Tiled editor.

```walnut
import module.graphics
import module.colors
import module.io

using std::graphics::TileMap;
using std::graphics::Texture;
using std::images::Image;

function main() -> int {
    Image: sheet = Image::make(32, 16, std::colors::predefined::white);
    sheet.fill_rect(0, 0, 16, 16, std::colors::predefined::forest_green);
    sheet.fill_rect(16, 0, 16, 16, std::colors::predefined::saddle_brown);
    TileMap: map = TileMap(16, 16);
    const unsigned long int: first = map.add_tileset(Texture::from_image(sheet), 16, 16);
    const unsigned long int: ground = map.add_layer("ground", 20, 15);
    map.fill_layer(ground, first);
    for (long int: x = 0; x < 20; ++x) {
        map.set_tile(ground, x, 12, first + 1);
    }
    map.set_solid(first + 1, true);
    std::graphics::TileMove: fall = map.move(40.0, 150.0, 12.0, 12.0, 0.0, 60.0);
    std::io::println("landed at y = ", fall.y, ", on the ground: ", fall.on_ground);
    return 0;
} end function main
```

This prints `landed at y = 180, on the ground: 1`: the 12-pixel box falling 60 pixels stops on top of the row of solid tiles at y = 192. Draw a map with the renderer's `draw_tilemap(map)` or `draw_tilemap(map, x, y)`.

Tiles are numbered by "gid": each tile sheet added with `add_tileset(texture, tile_width, tile_height)` (or with `margin` and `spacing` too) gets a range of numbers and gives back its first one, and 0 means no tile.

| Method | Does |
|---|---|
| `TileMap(tile_width, tile_height)`, `TileMap::load_tiled(path)` | Makes an empty map, or loads a Tiled `.json` map |
| `add_layer(name, width, height)`, `add_layer_csv(name, csv)` | Adds a layer and gives its number |
| `layer_count()`, `layer_index(name)`, `layer_name(layer)`, `layer_width(layer)`, `layer_height(layer)` | Layer details |
| `tile(layer, x, y)`, `set_tile(layer, x, y, gid)`, `fill_layer(layer, gid)`, `fill_rect(layer, x, y, w, h, gid)` | Reads and writes tiles |
| `set_layer_visible`, `set_layer_collides`, `set_layer_opacity`, `set_layer_tint`, `set_layer_offset`, `set_layer_parallax` | Layer settings |
| `set_solid(gid, on)`, `solid(gid)`, `solid_at(x, y)`, `solid_at_tile(x, y)`, `overlaps_solid(x, y, w, h)` | Collision |
| `move(x, y, w, h, dx, dy)` | Moves a box as far as the solid tiles allow and gives a `TileMove`: the new `x` and `y`, `hit_x`, `hit_y`, `on_ground`, `on_ceiling`, `on_left` and `on_right` |
| `raycast(x, y, dx, dy, max_distance)` | A `TileHit`: `hit`, `tile_x`, `tile_y`, `gid`, `distance`, the point `x` and `y`, and the surface `normal_x` and `normal_y` |
| `set_animation(gid, frames, seconds)` | Makes a tile cycle through other tiles; `update(dt)` advances it |
| `world_to_tile_x`, `world_to_tile_y`, `tile_to_world_x`, `tile_to_world_y`, `pixel_width()`, `pixel_height()` | Converting between pixels and tiles |

## Errors

Particle, material and lighting methods given an unknown preset, role, spread, setting or number throw a runtime error that says what was wrong. `Renderer::make`, `Texture::from_image`, `RenderTarget::make`, `load_font`, `begin_target`, `begin_3d`, `Model::load`, `TileMap::load_tiled` and the tile and mesh methods given a wrong number throw a `std::errors::graphics_error` when they can't do what was asked. `Texture::load` throws a [`std::errors::image_error`](images.md#errors) when the file can't be read. Their `what()` (or their `message` field) says why.

## Reference

Every public name in `graphics`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::errors::graphics_error` (class)

Thrown when a renderer can't start, a file can't be loaded, or a resource is used after it's gone.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `message` (field) | | `string` | What went wrong |
| `graphics_error(...)` | `(string: m)` | — | Makes the error with its message |
| `what` | `()` | `string` | The message |

### `std::graphics`

#### `Backend` (enum)

`best` (the default), `gpu`, `software`, `vulkan` or `opengl` Values: `best`, `gpu`, `software`, `vulkan`, `opengl`.

#### `BlendMode` (enum)

`normal`, `add`, `multiply` or `screen` Values: `normal`, `add`, `multiply`, `screen`.

#### `PaintStyle` (enum)

`fill`, `stroke` or `fill_and_stroke` Values: `fill`, `stroke`, `fill_and_stroke`.

#### `LineCap` (enum)

`flat`, `round` or `square` line ends Values: `flat`, `round`, `square`.

#### `LineJoin` (enum)

`miter`, `round` or `bevel` corners Values: `miter`, `round`, `bevel`.

#### `Origin` (enum)

Which point of a rectangle or sprite `x` and `y` give, such as `top_left` or `center` Values: `top_left`, `top_center`, `top_right`, `center_left`, `center`, `center_right`, `bottom_left`, `bottom_center`, `bottom_right`.

#### `Filter` (enum)

How a texture is sampled: `nearest` (pixel art) or `linear` Values: `nearest`, `bilinear`.

#### `Wrap` (enum)

What a texture does past its edges: `clamp`, `repeat` or `mirror` Values: `clamp`, `tile`, `mirror`.

#### `Spread` (enum)

What a gradient does past its ends: `pad`, `tile` or `mirror` Values: `pad`, `tile`, `mirror`.

#### `Cull` (enum)

Which triangle faces are skipped: `back`, `none` or `front` Values: `back`, `none`, `front`.

#### `Blend` (enum)

How a material blends: `opaque`, `alpha` or `additive` Values: `opaque`, `alpha`, `additive`.

#### `Shadow` (enum)

Whether a material casts shadows: `cast`, `no_shadow` or `cast_only` Values: `cast`, `no_shadow`, `cast_only`.

#### `MaterialPreset` (enum)

A ready-made material, such as `metal`, `wood` or `glossy_plastic` Values: `plain`, `double_sided`, `transparent`, `unlit`, `metal`, `polished_metal`, `brushed_metal`, `plastic`, `glossy_plastic`, `rubber`, `wood`, `stone`, `ceramic`, `fabric`.

#### `LightingPreset` (enum)

A ready-made lighting setup: `off`, `daylight`, `golden_hour`, `overcast`, `night`, `indoor` or `studio` Values: `off`, `daylight`, `golden_hour`, `overcast`, `night`, `indoor`, `studio`.

### `std::graphics::Point` (struct)

A 2D point.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `x` (field) | | `float` | The x coordinate |
| `y` (field) | | `float` | The y coordinate |
| `Point(...)` | `()`<br>`(float: px, float: py)` | — | (0, 0), or (x, y) |
| `operator+` | `(const Point&: o)` | `Point` | The sum |
| `operator-` | `(const Point&: o)` | `Point` | The difference |
| `operator*` | `(float: k)` | `Point` | Scaled by a number |
| `operator==` | `(const Point&: o)` | `bool` | True when the two are equal |
| `to_string` | `()` | `string` | Text such as `(3, 4)` |

### `std::graphics::Camera` (struct)

A 2D camera: where it looks, how far it's zoomed and its rotation.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `x` (field) | | `float` | The point at the center of the view, x |
| `y` (field) | | `float` | The point at the center of the view, y |
| `zoom` (field) | | `float` | How far it's zoomed in, 1 being normal |
| `rotation` (field) | | `float` | Its rotation in degrees |
| `Camera(...)` | `()`<br>`(float: cx, float: cy, float: z = 1.0)`<br>`(float: cx, float: cy, float: z, float: r)` | — | A camera at the origin, or at (x, y) |
| `move` | `(float: dx, float: dy)` | `void` | Moves it by (dx, dy) |
| `zoom_by` | `(float: factor)` | `void` | Multiplies the zoom |

### `std::graphics::Vec3` (struct)

A 3D vector.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `x` (field) | | `float` | The x part |
| `y` (field) | | `float` | The y part |
| `z` (field) | | `float` | The z part |
| `Vec3(...)` | `()`<br>`(float: vx, float: vy, float: vz)` | — | (0, 0, 0), or (x, y, z) |
| `operator+` | `(const Vec3&: o)` | `Vec3` | The sum |
| `operator-` | `(const Vec3&: o)`<br>`()` | `Vec3` | The difference |
| `operator*` | `(float: k)` | `Vec3` | Scaled by a number |
| `operator==` | `(const Vec3&: o)` | `bool` | True when the two are equal |
| `dot` | `(const Vec3&: o)` | `float` | The dot product |
| `cross` | `(const Vec3&: o)` | `Vec3` | The cross product |
| `length` | `()` | `float` | The length |
| `normalized` | `()` | `Vec3` | The same direction with length 1 |
| `to_string` | `()` | `string` | Text such as `(1, 2, 3)` |

### `std::graphics::Transform3D` (struct)

Places a mesh or model: position, rotation in degrees and scale.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `position` (field) | | `Vec3` | Where it is |
| `rotation` (field) | | `Vec3` | Degrees around x, y and z |
| `scale` (field) | | `Vec3` | The scale on each axis |
| `Transform3D(...)` | `()`<br>`(const Vec3&: p)`<br>`(const Vec3&: p, const Vec3&: r)`<br>`(const Vec3&: p, const Vec3&: r, const Vec3&: s)` | — | At the origin, unrotated, at scale 1 |
| `at` (static) | `(float: x, float: y, float: z)` | `Transform3D` | A transform at a position |
| `scaled` | `(float: k)` | `Transform3D` | A copy scaled by `k` |
| `rotated` | `(float: rx, float: ry, float: rz)` | `Transform3D` | A copy rotated by these degrees |

### `std::graphics::ScreenPoint` (struct)

Where a 3D point lands on screen, from `Camera3D::to_screen`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `x` (field) | | `float` | The screen x |
| `y` (field) | | `float` | The screen y |
| `depth` (field) | | `float` | How far away it is |
| `in_front` (field) | | `bool` | Whether it's in front of the camera |
| `on_screen` (field) | | `bool` | Whether it's in the view |
| `ScreenPoint(...)` | `()` | — | An empty point |

### `std::graphics::TileMove` (struct)

What `TileMap::move` gives: the new position and which sides hit something.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `x` (field) | | `float` | The new x |
| `y` (field) | | `float` | The new y |
| `hit_x` (field) | | `bool` | Whether it hit something sideways |
| `hit_y` (field) | | `bool` | Whether it hit something up or down |
| `on_ground` (field) | | `bool` | Whether it's standing on a solid tile |
| `on_ceiling` (field) | | `bool` | Whether it hit a ceiling |
| `on_left` (field) | | `bool` | Whether it hit something on the left |
| `on_right` (field) | | `bool` | Whether it hit something on the right |
| `TileMove(...)` | `()` | — | No move |

### `std::graphics::TileHit` (struct)

What `TileMap::raycast` gives.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `hit` (field) | | `bool` | Whether the ray hit a solid tile |
| `tile_x` (field) | | `long int` | The tile's column |
| `tile_y` (field) | | `long int` | The tile's row |
| `gid` (field) | | `unsigned long int` | The tile's id |
| `distance` (field) | | `float` | How far along the ray |
| `x` (field) | | `float` | The hit point's x |
| `y` (field) | | `float` | The hit point's y |
| `normal_x` (field) | | `float` | The surface normal's x |
| `normal_y` (field) | | `float` | The surface normal's y |
| `TileHit(...)` | `()` | — | No hit |

### `std::graphics::Gradient` (class)

A linear or radial color gradient for a `Paint`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Gradient(...)` | `()` | — | An empty gradient |
| `linear` (static) | `(float: x0, float: y0, float: x1, float: y1)`<br>`(float: x0, float: y0, float: x1, float: y1, const Color&: start_color, const Color&: end_color)` | `Gradient` | A gradient along a line, with optional end colors |
| `radial` (static) | `(float: cx, float: cy, float: radius)`<br>`(float: cx, float: cy, float: radius, const Color&: inner, const Color&: outer)` | `Gradient` | A gradient out from a center, with optional end colors |
| `add_stop` | `(float: position, const Color&: c)` | `void` | A color at a position from 0 to 1 |
| `set_spread` | `(Spread: s)` | `void` | What happens past the ends |
| `set_focal` | `(float: fx, float: fy)` | `void` | Moves a radial gradient's focus |
| `stop_count` | `()` | `unsigned long int` | How many stops |
| `color_at` | `(float: t)` | `Color` | The color at a position |

### `std::graphics::Paint` (class)

How a shape is drawn: fill, stroke, line style, opacity and gradient.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Paint(...)` | `()` | — | A white fill |
| `fill` (static) | `(const Color&: c)` | `Paint` | A solid fill |
| `stroke` (static) | `(const Color&: c, float: width = 1.0)` | `Paint` | An outline only |
| `fill_and_stroke` (static) | `(const Color&: fill_color, const Color&: stroke_color, float: width = 1.0)` | `Paint` | Both a fill and an outline |
| `gradient` (static) | `(const Gradient&: g)` | `Paint` | A fill with a gradient |
| `set_fill_color` | `(const Color&: c)` | `void` | The fill color |
| `set_stroke` | `(const Color&: c, float: width = 1.0)` | `void` | The outline color and width |
| `set_style` | `(PaintStyle: s)` | `void` | Fill, stroke or both |
| `set_line_cap` | `(LineCap: c)` | `void` | How lines end |
| `set_line_join` | `(LineJoin: j)` | `void` | How lines meet |
| `set_origin` | `(Origin: o)` | `void` | Which point of a rectangle `x` and `y` give |
| `set_opacity` | `(float: opacity)` | `void` | How opaque it is, 0 to 1 |
| `set_angles` | `(float: start_degrees, float: end_degrees)` | `void` | The start and sweep of an arc, in degrees |
| `set_stroke_gradient` | `(const Gradient&: g)` | `void` | A gradient for the outline |
| `stroke_width` | `()` | `float` | The outline width |
| `fill_color` | `()` | `Color` | The fill color |
| `stroke_color` | `()` | `Color` | The outline color |
| `style` | `()` | `PaintStyle` | Fill, stroke or both |

### `std::graphics::Path` (class)

A shape made of lines and curves.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Path(...)` | `()` | — | An empty path |
| `circle` (static) | `(float: cx, float: cy, float: radius)` | `Path` | A circle path |
| `ellipse` (static) | `(float: cx, float: cy, float: rx, float: ry)` | `Path` | An ellipse path |
| `rounded_rect` (static) | `(float: x, float: y, float: w, float: h, float: radius)` | `Path` | A rectangle with round corners |
| `move_to` | `(float: x, float: y)` | `void` | Starts a new piece at a point |
| `line_to` | `(float: x, float: y)` | `void` | A straight line to a point |
| `quad_to` | `(float: cx, float: cy, float: x, float: y)` | `void` | A quadratic curve to a point |
| `cubic_to` | `(float: c1x, float: c1y, float: c2x, float: c2y, float: x, float: y)` | `void` | A cubic curve to a point |
| `arc_to` | `(float: cx, float: cy, float: rx, float: ry, float: start_degrees, float: sweep_degrees)` | `void` | An arc to a point |
| `close` | `()` | `void` | Joins back to the piece's start |
| `clear` | `()` | `void` | Empties it |
| `empty` | `()` | `bool` | Whether it's empty |

### `std::graphics::Texture` (class)

An image on the graphics card, for fast drawing.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Texture(...)` | `()`<br>`(const Image&: img, unsigned long int: filter, unsigned long int: wrap)` | — | No texture |
| `from_image` (static) | `(const Image&: img, Filter: filter = Filter::nearest, Wrap: wrap = Wrap::clamp)` | `Texture` | A texture from an image, in sRGB |
| `load` (static) | `(const string&: path, Filter: filter = Filter::nearest, Wrap: wrap = Wrap::clamp)` | `Texture` | A texture from an image file, in sRGB |
| `valid` | `()` | `bool` | Whether it holds a picture |
| `width` | `()` | `unsigned long int` | The width |
| `height` | `()` | `unsigned long int` | The height |
| `to_image` | `()` | `Image` | The picture as an `Image` |
| `set_filter` | `(Filter: f)` | `void` | How it's sampled |
| `filter` | `()` | `Filter` | How it's sampled |
| `set_wrap` | `(Wrap: m)` | `void` | What happens past its edges |
| `set_role` | `(const string&: role)` | `void` | What it's for, such as `"normal"`, so data maps are read as linear |
| `set_color_space` | `(const string&: space)` | `void` | sRGB or linear |
| `color_space` | `()` | `string` | sRGB or linear |
| `set_mipmaps` | `(bool: on)` | `void` | Makes smaller copies for distant drawing |
| `mipmaps` | `()` | `bool` | Whether it has mipmaps |
| `load_as` (static) | `(const string&: path, const string&: role, Filter: filter = Filter::bilinear, Wrap: wrap = Wrap::tile)` | `Texture` | Loads a file for a role, such as a normal or ORM map |
| `from_image_as` (static) | `(const Image&: img, const string&: role, Filter: filter = Filter::bilinear, Wrap: wrap = Wrap::tile)` | `Texture` | Makes a texture from an image for a role |

### `std::graphics::Sprite` (class)

A texture placed in the world, with position, rotation, scale, tint and animation frames.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Sprite(...)` | `()`<br>`(const Texture&: texture)` | — | An empty sprite, or one showing a texture |
| `at` (static) | `(const Texture&: texture, float: x, float: y)` | `Sprite` | A sprite showing a texture at (x, y) |
| `x` | `()` | `float` | Its x |
| `y` | `()` | `float` | Its y |
| `set_position` | `(float: x, float: y)` | `void` | Moves it to (x, y) |
| `move` | `(float: dx, float: dy)` | `void` | Moves it by (dx, dy) |
| `move_forward` | `(float: forward, float: sideways = 0.0)` | `void` | Moves it along the way it faces |
| `rotation` | `()` | `float` | Its rotation in degrees |
| `set_rotation` | `(float: degrees)` | `void` | Sets its rotation |
| `rotate` | `(float: degrees)` | `void` | Turns it by degrees |
| `look_at` | `(float: x, float: y, float: offset_degrees = 0.0)` | `void` | Turns it to face a point |
| `scale_x` | `()` | `float` | Its horizontal scale |
| `scale_y` | `()` | `float` | Its vertical scale |
| `set_scale` | `(float: sx, float: sy)`<br>`(float: s)` | `void` | Sets its scale |
| `set_size` | `(float: w, float: h)` | `void` | Scales it to a size in pixels |
| `fit_size` | `(float: w, float: h)` | `void` | Scales it to fit inside a size, keeping its shape |
| `width` | `()` | `float` | Its drawn width |
| `height` | `()` | `float` | Its drawn height |
| `set_flip` | `(bool: horizontal, bool: vertical)` | `void` | Mirrors it horizontally or vertically |
| `flipped_h` | `()` | `bool` | Whether it's mirrored horizontally |
| `flipped_v` | `()` | `bool` | Whether it's mirrored vertically |
| `set_pivot` | `(float: nx, float: ny)` | `void` | The point it turns and scales around, 0 to 1 across its size |
| `set_opacity` | `(float: opacity)` | `void` | How opaque it is |
| `opacity` | `()` | `float` | How opaque it is |
| `set_visible` | `(bool: visible)` | `void` | Shows or hides it |
| `visible` | `()` | `bool` | Whether it's shown |
| `set_z_order` | `(long int: z)` | `void` | Its draw order |
| `z_order` | `()` | `long int` | Its draw order |
| `clear_tint` | `()` | `void` | Removes the tint |
| `set_texture` | `(const Texture&: texture)` | `void` | Shows another texture |
| `set_source_rect` | `(long int: x, long int: y, unsigned long int: w, unsigned long int: h)` | `void` | Shows only part of the texture |
| `reset_source_rect` | `()` | `void` | Shows the whole texture |
| `set_frame` | `(unsigned long int: index, unsigned long int: frame_width, unsigned long int: frame_height, unsigned long int: columns = 0)` | `bool` | Shows one frame of a sprite sheet |
| `contains` | `(float: x, float: y)` | `bool` | Whether a point is inside it |
| `overlaps` | `(const Sprite&: other)` | `bool` | Whether it overlaps another sprite |
| `bounds_x` | `()` | `float` | Its bounding box's left edge |
| `bounds_y` | `()` | `float` | Its bounding box's top edge |
| `bounds_width` | `()` | `float` | Its bounding box's width |
| `bounds_height` | `()` | `float` | Its bounding box's height |
| `set_origin` | `(Origin: o)` | `void` | Which point `x` and `y` give |
| `set_tint` | `(const Color&: c)` | `void` | Multiplies its colors by a color |
| `tint` | `()` | `Color` | The tint |
| `set_blend_mode` | `(BlendMode: m)` | `void` | How it blends with what's behind |

### `std::graphics::RenderTarget` (class)

An off-screen picture to draw into and then draw like an image.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `RenderTarget(...)` | `()`<br>`(unsigned long int: width, unsigned long int: height, unsigned long int: filter)` | — | No target |
| `make` (static) | `(unsigned long int: width, unsigned long int: height, Filter: filter = Filter::bilinear)` | `RenderTarget` | A target of a size |
| `valid` | `()` | `bool` | Whether it can be drawn into |
| `width` | `()` | `unsigned long int` | The width |
| `height` | `()` | `unsigned long int` | The height |
| `resize` | `(unsigned long int: width, unsigned long int: height)` | `void` | Changes the size |

### `std::graphics::Camera3D` (class)

A 3D camera with perspective or orthographic projection.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Camera3D(...)` | `()`<br>`(float: x, float: y, float: z, float: fov)` | — | A camera at the origin |
| `at` (static) | `(float: x, float: y, float: z, float: fov_degrees = 60.0)` | `Camera3D` | A camera at a position |
| `set_viewport` | `(unsigned long int: width, unsigned long int: height)` | `void` | The screen size it draws to |
| `set_position` | `(float: x, float: y, float: z)`<br>`(const Vec3&: p)` | `void` | Moves it |
| `x` | `()` | `float` | Its x |
| `y` | `()` | `float` | Its y |
| `z` | `()` | `float` | Its z |
| `move` | `(float: dx, float: dy, float: dz)` | `void` | Moves it in world space |
| `move_local` | `(float: right, float: up, float: forward)` | `void` | Moves it along its own axes |
| `move_flat` | `(float: forward, float: right, float: up)` | `void` | Moves it along its own axes, staying level |
| `set_rotation` | `(float: yaw, float: pitch, float: roll)` | `void` | Sets yaw, pitch and roll in degrees |
| `yaw` | `()` | `float` | The turn left and right |
| `pitch` | `()` | `float` | The tilt up and down |
| `roll` | `()` | `float` | The tilt sideways |
| `turn` | `(float: dyaw, float: dpitch)` | `void` | Turns it by yaw and pitch |
| `set_pitch_limit` | `(float: degrees)` | `void` | How far it may look up and down |
| `look_at` | `(float: x, float: y, float: z)`<br>`(const Vec3&: p)` | `void` | Turns it to face a point |
| `set_perspective` | `(float: fov_degrees, float: near_plane, float: far_plane)` | `void` | Perspective projection with a field of view and near and far planes |
| `set_orthographic` | `(float: height, float: near_plane, float: far_plane)` | `void` | Orthographic projection |
| `fov` | `()` | `float` | The field of view |
| `set_fov` | `(float: degrees)` | `void` | Sets the field of view |
| `near_plane` | `()` | `float` | The nearest distance drawn |
| `far_plane` | `()` | `float` | The farthest distance drawn |
| `visible_point` | `(float: x, float: y, float: z)` | `bool` | Whether a point is in view |
| `visible_sphere` | `(float: x, float: y, float: z, float: radius)` | `bool` | Whether a sphere is in view |
| `position` | `()` | `Vec3` | Where it is |
| `forward` | `()` | `Vec3` | The way it faces |
| `right` | `()` | `Vec3` | Its right direction |
| `up` | `()` | `Vec3` | Its up direction |
| `to_screen` | `(const Vec3&: p)` | `ScreenPoint` | Where a 3D point lands on screen |

### `std::graphics::Mesh` (class)

3D geometry: vertices and triangles.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Mesh(...)` | `()` | — | An empty mesh |
| `box` (static) | `(float: width, float: height, float: depth, const Color&: c = Color(255, 255, 255))` | `Mesh` | A box |
| `cube` (static) | `(float: size, const Color&: c = Color(255, 255, 255))` | `Mesh` | A cube |
| `plane` (static) | `(float: width, float: depth, const Color&: c = Color(255, 255, 255), unsigned long int: divisions = 1)` | `Mesh` | A flat rectangle |
| `sphere` (static) | `(float: radius, const Color&: c = Color(255, 255, 255))`<br>`(float: radius, const Color&: c, unsigned long int: segments, unsigned long int: rings)` | `Mesh` | A sphere |
| `cylinder` (static) | `(float: radius, float: height, const Color&: c = Color(255, 255, 255), unsigned long int: segments = 32)` | `Mesh` | A cylinder |
| `add_vertex` | `(const Vec3&: position, const Vec3&: normal, const Color&: c)`<br>`(const Vec3&: position, const Vec3&: normal, const Color&: c, float: u, float: v)` | `unsigned long int` | Adds a vertex with a normal, color and optional texture coordinates, and gives its number |
| `add_triangle` | `(unsigned long int: a, unsigned long int: b, unsigned long int: c)` | `void` | Adds a triangle of three vertices |
| `add_quad` | `(unsigned long int: a, unsigned long int: b, unsigned long int: c, unsigned long int: d)` | `void` | Adds a quad of four vertices as two triangles |
| `clear` | `()` | `void` | Empties it |
| `vertex_count` | `()` | `unsigned long int` | How many vertices |
| `triangle_count` | `()` | `unsigned long int` | How many triangles |
| `empty` | `()` | `bool` | Whether it's empty |

### `std::graphics::Material` (class)

How a mesh's surface looks: color, textures, metal and roughness, lighting and blending.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Material(...)` | `()` | — | A plain white material |
| `make` (static) | `(MaterialPreset: preset = MaterialPreset::plain)` | `Material` | A material from a preset |
| `glowing` (static) | `(const Color&: c, float: strength = 1.0)` | `Material` | A material that glows with a color |
| `physical` (static) | `(float: metallic, float: roughness)` | `Material` | A material with a color, metalness and roughness |
| `textured` (static) | `(const Texture&: t)` | `Material` | A material showing a texture |
| `set_texture` | `(const Texture&: t)` | `void` | The color texture |
| `clear_texture` | `()` | `void` | Removes the color texture |
| `has_texture` | `()` | `bool` | Whether it has a color texture |
| `set_lit` | `(bool: on)` | `void` | Sets whether lighting affects it |
| `lit` | `()` | `bool` | Whether lighting affects it |
| `set_depth` | `(bool: test, bool: write)` | `void` | Sets whether it tests and writes depth |
| `set_fog` | `(bool: on)` | `void` | Sets whether fog affects it |
| `set_pbr` | `(float: metallic, float: roughness)` | `void` | Metalness and roughness |
| `set_occlusion` | `(float: amount)` | `void` | How much ambient occlusion darkens it |
| `set_layer_normal_map` | `(unsigned long int: index, const Texture&: normal)` | `void` | Gives a blend layer bumps |
| `set_splat_map` | `(const Texture&: weights)` | `void` | The weight texture for layers 0 to 3 |
| `set_second_splat_map` | `(const Texture&: weights)` | `void` | The weight texture for layers 4 to 7 |
| `set_height_blend` | `(float: depth)` | `void` | Blends layers by height for sharper edges |
| `set_splat_triplanar` | `(bool: on)` | `void` | Maps the layers from the three axes |
| `clear_layers` | `()` | `void` | Removes every blend layer |
| `layer_count` | `()` | `unsigned long int` | How many blend layers |
| `set_soft` | `(bool: on, float: distance = 0.5, float: near_fade = 0.0)` | `void` | Softens where it meets other surfaces |
| `set_layer` | `(unsigned long int: index, const Texture&: t, float: tiling = 1.0, const Color&: tint = Color(255, 255, 255))` | `void` | Sets a blend layer's texture, tiling and tint |
| `metallic` | `()` | `float` | How metallic it is |
| `roughness` | `()` | `float` | How rough it is |
| `set_cull` | `(Cull: c)` | `void` | Which faces are skipped |
| `set_blend` | `(Blend: b)` | `void` | How it blends |
| `set_shadow` | `(Shadow: mode)` | `void` | Sets whether it casts shadows |
| `set_emissive` | `(const Color&: c, float: strength = 1.0)` | `void` | A glow color and strength |
| `set_reflectivity` | `(float: amount)` | `void` | How much it reflects |
| `reflectivity` | `()` | `float` | How much it reflects |
| `set_normal_map` | `(const Texture&: t, float: strength)`<br>`(const Texture&: t)` | `void` | Surface detail from a normal map |
| `set_orm_map` | `(const Texture&: t, bool: has_occlusion)`<br>`(const Texture&: t)` | `void` | Occlusion, roughness and metal from one texture |
| `set_emissive_map` | `(const Texture&: t)` | `void` | Where it glows |
| `set_opacity_map` | `(const Texture&: t)` | `void` | Where it's see-through |
| `has_normal_map` | `()` | `bool` | Whether it has a normal map |
| `has_orm_map` | `()` | `bool` | Whether it has an ORM map |
| `has_emissive_map` | `()` | `bool` | Whether it has an emissive map |
| `has_opacity_map` | `()` | `bool` | Whether it has an opacity map |
| `clear_maps` | `()` | `void` | Removes every map but the color texture |
| `set_alpha_cutoff` | `(float: cutoff)` | `void` | Pixels less opaque than this aren't drawn |
| `set_tiling` | `(float: u, float: v)` | `void` | Repeats the textures |
| `set_offset` | `(float: u, float: v)` | `void` | Slides the textures |
| `set_uv_rotation` | `(float: degrees)` | `void` | Turns the textures |
| `set_triplanar` | `(bool: on, float: scale)`<br>`(bool: on)` | `void` | Maps textures from the three axes, for meshes with no texture coordinates |
| `set_triplanar_sharpness` | `(float: sharpness)` | `void` | How sharply triplanar mapping switches axes |

### `std::graphics::Lighting` (class)

A full 3D lighting setup: sun, sky, shadows, point lights, fog and effects.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Lighting(...)` | `()` | — | No lighting |
| `make` (static) | `(LightingPreset: preset = LightingPreset::off)` | `Lighting` | Lighting from a preset |
| `quality` (static) | `(const string&: level)` | `Lighting` | Lighting built like Voxelspire's `"low"`, `"medium"`, `"high"` or `"ultra"` presets |
| `set_ambient_occlusion` | `(bool: on, float: radius = 0.0, float: strength = 0.0)` | `void` | Turns ambient occlusion on or off |
| `set_light_shafts` | `(bool: on)` | `void` | Turns light shafts on or off |
| `set_volumetric_light` | `(bool: on, float: density = 0.0)` | `void` | Turns volumetric light on or off |
| `set_point_shadows` | `(bool: on)` | `void` | Turns point-light shadows on or off |
| `set_screen_reflections` | `(bool: on)` | `void` | Turns screen-space reflections on or off |
| `set_fog` | `(float: density, float: start)` | `void` | Distance fog |
| `set_saturation` | `(float: saturation)` | `void` | Color saturation |
| `set_max_light` | `(float: brightest)` | `void` | The brightest the image may get |
| `clear_capsule_shadows` | `()` | `void` | Removes every capsule shadow |
| `add_capsule_shadow` | `(const Vec3&: start, const Vec3&: finish, float: radius)` | `unsigned long int` | Adds a cheap soft shadow for a character, giving its index |
| `move_capsule_shadow` | `(unsigned long int: index, const Vec3&: start, const Vec3&: finish)` | `void` | Moves a capsule shadow |
| `set_enabled` | `(bool: on)` | `void` | Turns lighting on or off |
| `enabled` | `()` | `bool` | Whether it's on |
| `set_ambient` | `(float: amount)` | `void` | The ambient light |
| `set_shadows` | `(bool: on)` | `void` | Turns sun shadows on or off |
| `set_shadow_distance` | `(float: meters)` | `void` | How far real shadows reach |
| `set_shadow_resolution` | `(unsigned long int: pixels)` | `void` | The shadow map size |
| `set_layered_shadows` | `(bool: on)` | `void` | Caches shadows of still things |
| `set_soft_shadows` | `(bool: on)` | `void` | Softens shadow edges |
| `set_atmosphere` | `(bool: on)` | `void` | Turns the sky's atmosphere on or off |
| `set_exposure` | `(float: exposure)` | `void` | How bright the image is |
| `clear_point_lights` | `()` | `void` | Removes every point light |
| `point_light_count` | `()` | `unsigned long int` | How many point lights |
| `set_sun` | `(const Vec3&: direction, const Color&: c = Color(255, 244, 222), float: intensity = 1.0)` | `void` | The sun's direction, color and strength |
| `set_sky` | `(const Color&: c, float: intensity = 1.0)` | `void` | The sky's colors |
| `add_point_light` | `(const Vec3&: position, const Color&: c)`<br>`(const Vec3&: position, const Color&: c, float: intensity, float: radius)` | `unsigned long int` | Adds a point light (up to 64), giving its number |
| `move_point_light` | `(unsigned long int: index, const Vec3&: position)` | `void` | Moves a point light |
| `set_point_light_falloff` | `(unsigned long int: index, const string&: spread, float: spill, float: reference_distance)`<br>`(unsigned long int: index, const string&: spread)`<br>`(unsigned long int: index, const string&: spread, float: spill)` | `void` | How a point light fades: `"blob"` or `"natural"`, with spill and a reference distance |
| `point_light_falloff` | `(unsigned long int: index)` | `string` | A point light's falloff |
| `point_light_spill` | `(unsigned long int: index)` | `float` | A point light's spill |
| `point_light_reference` | `(unsigned long int: index)` | `float` | A point light's reference distance |

### `std::graphics::Visibility` (class)

Decides what's worth drawing each frame: frustum and occlusion culling, levels of detail and shadow levels.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Visibility(...)` | `()` | — | No objects |
| `add` | `(float: x0, float: y0, float: z0, float: x1, float: y1, float: z1, bool: occluder, bool: caster)`<br>`(float: x0, float: y0, float: z0, float: x1, float: y1, float: z1)` | `unsigned long int` | Adds an object's box, optionally as an occluder or shadow caster, giving its number |
| `update` | `(unsigned long int: object, float: x0, float: y0, float: z0, float: x1, float: y1, float: z1)` | `void` | Moves an object's box |
| `remove` | `(unsigned long int: object)` | `void` | Removes an object |
| `set_lods` | `(unsigned long int: object, float: first, float: second, float: third)` | `void` | The distances where an object switches detail levels |
| `set_always` | `(unsigned long int: object, bool: on)` | `void` | Keeps an object drawn whatever the tests say |
| `set_occlusion` | `(bool: on)` | `void` | Turns occlusion culling on or off |
| `set_max_distance` | `(float: meters)` | `void` | The farthest anything is drawn |
| `set_min_pixels` | `(float: pixels)` | `void` | The smallest size on screen still drawn |
| `set_shadow_distances` | `(float: real, float: blob)` | `void` | Where shadows switch from real to blob to none |
| `set_up_axis` | `(unsigned long int: axis)` | `void` | Which axis is up for blobs |
| `cull` | `(const Camera3D&: camera)` | `void` | Works out what's visible from a camera |
| `visible` | `(unsigned long int: object)` | `bool` | Whether an object should be drawn |
| `occluded` | `(unsigned long int: object)` | `bool` | Whether something in front hides it |
| `lod` | `(unsigned long int: object)` | `unsigned long int` | The detail level to draw it at (0 is the most detailed) |
| `shadow` | `(unsigned long int: object)` | `unsigned long int` | 0 for a real shadow, 1 for a blob, 2 for none |
| `visible_count` | `()` | `unsigned long int` | How many are visible |
| `occluded_count` | `()` | `unsigned long int` | How many are hidden behind others |
| `culled_count` | `()` | `unsigned long int` | How many are out of view |
| `blob_count` | `()` | `unsigned long int` | How many blob shadows to draw |
| `blob_x` | `(unsigned long int: index)` | `float` | Blob `i`'s x |
| `blob_y` | `(unsigned long int: index)` | `float` | Blob `i`'s y |
| `blob_z` | `(unsigned long int: index)` | `float` | Blob `i`'s z |
| `blob_radius` | `(unsigned long int: index)` | `float` | Blob `i`'s radius |
| `blob_opacity` | `(unsigned long int: index)` | `float` | Blob `i`'s opacity |

### `std::graphics::LodGrid` (class)

A quadtree of ground tiles, fine near the camera and coarse far away, for streaming terrain.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `LodGrid(...)` | `()` | — | An empty grid |
| `setup` | `(float: world_size, float: base_distance, unsigned long int: levels, unsigned long int: up_axis)` | `void` | The world size, base distance, number of levels and up axis |
| `set_origin` | `(float: x, float: y, float: z)` | `void` | The grid's origin |
| `update` | `(float: x, float: y, float: z)` | `bool` | Updates the tiles for a camera position; `true` when they changed |
| `tile_count` | `()` | `unsigned long int` | How many tiles |
| `tile_x` | `(unsigned long int: index)` | `float` | Tile `i`'s x |
| `tile_y` | `(unsigned long int: index)` | `float` | Tile `i`'s y |
| `tile_z` | `(unsigned long int: index)` | `float` | Tile `i`'s z |
| `tile_size` | `(unsigned long int: index)` | `float` | Tile `i`'s size |
| `tile_level` | `(unsigned long int: index)` | `unsigned long int` | Tile `i`'s level |
| `tile_key` | `(unsigned long int: index)` | `unsigned long int` | Tile `i`'s key |
| `added_count` | `()` | `unsigned long int` | How many tiles were added |
| `added_key` | `(unsigned long int: index)` | `unsigned long int` | Added tile `i`'s key |
| `removed_count` | `()` | `unsigned long int` | How many tiles were removed |
| `removed_key` | `(unsigned long int: index)` | `unsigned long int` | Removed tile `i`'s key |
| `level_at` | `(float: x, float: y, float: z)` | `unsigned long int` | The tile level under a point |

### `std::graphics::Model` (class)

A 3D model loaded from a file, with its animations.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Model(...)` | `()` | — | No model |
| `load` (static) | `(const string&: path, float: scale = 1.0, bool: z_up = true)` | `Model` | Loads a model file such as glTF |
| `valid` | `()` | `bool` | Whether it loaded |
| `vertex_count` | `()` | `unsigned long int` | How many vertices |
| `find_animation` | `(const string&: name)` | `unsigned long int` | An animation's index by name, or `std::npos` |
| `bounds_min` | `()` | `Vec3` | The low corner of its bounding box |
| `bounds_max` | `()` | `Vec3` | The high corner of its bounding box |

### `std::graphics::Animator` (class)

Plays a model's animation.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Animator(...)` | `()`<br>`(const Model&: model)` | — | No animator |
| `play` | `(const string&: name, bool: loop = true, float: fade_seconds = 0.0)`<br>`(const string&: name, bool: loop, float: fade_seconds, float: speed)`<br>`(unsigned long int: index, bool: loop = true, float: fade_seconds = 0.0)`<br>`(unsigned long int: index, bool: loop, float: fade_seconds, float: speed)` | `bool` | Plays one of a model's animations, looping or once |
| `valid` | `()` | `bool` | Whether it's playing a model |
| `stop` | `()` | `void` | Stops |
| `set_speed` | `(float: speed)` | `void` | The playback speed |
| `set_time` | `(float: seconds)` | `void` | Jumps to a time |
| `time` | `()` | `float` | Where it is |
| `duration` | `()` | `float` | The animation's length |
| `finished` | `()` | `bool` | Whether a non-looping animation has ended |
| `current` | `()` | `unsigned long int` | The animation playing |
| `update` | `(float: dt)` | `void` | Moves the animation on by `dt` seconds |

### `std::graphics::TileMap` (class)

A 2D tile map with layers, collision and Tiled loading.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `TileMap(...)` | `()`<br>`(unsigned long int: tile_width, unsigned long int: tile_height)` | — | An empty map with a tile size |
| `load_tiled` (static) | `(const string&: path)` | `TileMap` | Loads a Tiled `.json` map |
| `tile_width` | `()` | `unsigned long int` | A tile's width |
| `tile_height` | `()` | `unsigned long int` | A tile's height |
| `tileset_count` | `()` | `unsigned long int` | How many tilesets |
| `layer_count` | `()` | `unsigned long int` | How many layers |
| `layer_index` | `(const string&: name)` | `unsigned long int` | A layer's number by name |
| `layer_name` | `(unsigned long int: layer)` | `string` | A layer's name |
| `layer_width` | `(unsigned long int: layer)` | `unsigned long int` | A layer's width in tiles |
| `layer_height` | `(unsigned long int: layer)` | `unsigned long int` | A layer's height in tiles |
| `add_layer` | `(const string&: name, unsigned long int: width, unsigned long int: height)` | `unsigned long int` | Adds a layer and gives its number |
| `set_layer_visible` | `(unsigned long int: layer, bool: visible)` | `void` | Shows or hides a layer |
| `set_layer_collides` | `(unsigned long int: layer, bool: collides)` | `void` | Sets whether a layer's tiles can be solid |
| `set_layer_opacity` | `(unsigned long int: layer, float: opacity)` | `void` | A layer's opacity |
| `set_layer_offset` | `(unsigned long int: layer, float: x, float: y)` | `void` | A layer's offset in pixels |
| `set_layer_parallax` | `(unsigned long int: layer, float: x, float: y)` | `void` | How fast a layer scrolls with the camera |
| `set_solid` | `(unsigned long int: gid, bool: solid)` | `void` | Sets whether a tile id is solid |
| `solid` | `(unsigned long int: gid)` | `bool` | Whether a tile id is solid |
| `update` | `(float: dt)` | `void` | Advances tile animations |
| `world_to_tile_x` | `(float: x)` | `long int` | A pixel x as a column |
| `world_to_tile_y` | `(float: y)` | `long int` | A pixel y as a row |
| `tile_to_world_x` | `(long int: x)` | `float` | A column as a pixel x |
| `tile_to_world_y` | `(long int: y)` | `float` | A row as a pixel y |
| `solid_at_tile` | `(long int: x, long int: y)` | `bool` | Whether a tile is solid |
| `solid_at` | `(float: x, float: y)` | `bool` | Whether the tile at a pixel is solid |
| `overlaps_solid` | `(float: x, float: y, float: w, float: h)` | `bool` | Whether a box touches a solid tile |
| `pixel_width` | `()` | `float` | The map's width in pixels |
| `pixel_height` | `()` | `float` | The map's height in pixels |
| `get` | `(unsigned long int: layer, long int: x, long int: y)` | `unsigned long int` | A tile's id |
| `set` | `(unsigned long int: layer, long int: x, long int: y, unsigned long int: gid)` | `void` | Sets a tile's id |
| `fill` | `(unsigned long int: layer, unsigned long int: gid)` | `void` | Sets every tile of a layer |
| `fill_rect` | `(unsigned long int: layer, long int: x, long int: y, unsigned long int: w, unsigned long int: h, unsigned long int: gid)` | `void` | Sets a rectangle of tiles |
| `add_tileset` | `(const Texture&: texture, unsigned long int: tile_width, unsigned long int: tile_height)`<br>`(const Texture&: texture, unsigned long int: tile_width, unsigned long int: tile_height, unsigned long int: margin, unsigned long int: spacing)` | `unsigned long int` | Adds a tileset texture |
| `add_layer_csv` | `(const string&: name, const string&: csv, unsigned long int: id_offset = 0)` | `unsigned long int` | Adds a layer from CSV tile ids |
| `tile` | `(unsigned long int: layer, long int: x, long int: y)` | `unsigned long int` | A tile's id |
| `set_tile` | `(unsigned long int: layer, long int: x, long int: y, unsigned long int: gid)` | `void` | Sets a tile's id |
| `fill_layer` | `(unsigned long int: layer, unsigned long int: gid)` | `void` | Sets every tile of a layer |
| `set_layer_tint` | `(unsigned long int: layer, const Color&: c)` | `void` | A layer's tint |
| `set_animation` | `(unsigned long int: gid, const std::collections::Vector<unsigned long int>&: frames, const std::collections::Vector<float>&: seconds)` | `void` | Makes a tile cycle through other tiles |
| `move` | `(float: x, float: y, float: w, float: h, float: dx, float: dy)` | `TileMove` | Moves a box as far as the solid tiles allow |
| `raycast` | `(float: ox, float: oy, float: dx, float: dy, float: max_distance)` | `TileHit` | Casts a ray against the solid tiles |

### `std::graphics::Renderer` (class)

Draws into a window: shapes, images, text, sprites, 3D and tile maps, on the best backend it can.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Renderer(...)` | `()`<br>`(const Window&: window, unsigned long int: backend, bool: vsync)` | — | No renderer |
| `make` (static) | `(const Window&: window, Backend: backend = Backend::best, bool: vsync = false)` | `Renderer` | Starts drawing into a window, with an optional backend and vsync. Throws a `graphics_error` when it can't |
| `is_ready` | `()` | `bool` | Whether it can draw |
| `backend_name` | `()` | `string` | The backend in use |
| `is_gpu` | `()` | `bool` | Whether it's using the graphics card |
| `set_vsync` | `(bool: on)` | `void` | Waits for the display before showing a frame |
| `vsync` | `()` | `bool` | Whether vsync is on |
| `width` | `()` | `unsigned long int` | The drawing area's width |
| `height` | `()` | `unsigned long int` | The drawing area's height |
| `frame_ms` | `()` | `float` | How long the last frame took |
| `begin_frame` | `()` | `void` | Starts a frame |
| `present` | `()` | `void` | Shows the frame |
| `capture` | `()` | `Image` | The last frame shown, as an `Image` (empty on the software backend) |
| `push` | `()` | `void` | Saves the transform |
| `pop` | `()` | `void` | Restores the transform |
| `reset_transform` | `()` | `void` | Goes back to no transform |
| `translate` | `(float: dx, float: dy)` | `void` | Moves later drawing |
| `rotate` | `(float: degrees)` | `void` | Turns later drawing |
| `scale` | `(float: sx, float: sy)`<br>`(float: s)` | `void` | Scales later drawing |
| `set_clip` | `(float: x, float: y, float: w, float: h)` | `void` | Limits drawing to a rectangle |
| `reset_clip` | `()` | `void` | Removes the clip |
| `end_camera` | `()` | `void` | Stops drawing through a camera |
| `end_target` | `()` | `void` | Goes back to drawing into the window |
| `read_target` | `(const RenderTarget&: target)` | `Image` | A target's picture as an `Image` |
| `clear` | `(const Color&: c = Color(0, 0, 0))` | `void` | Fills the frame with one color |
| `set_blend_mode` | `(BlendMode: m)` | `void` | How drawing blends |
| `blend_mode` | `()` | `BlendMode` | How drawing blends |
| `begin_camera` | `(const Camera&: camera)` | `void` | Draws a 2D world through a `Camera` |
| `draw_pixel` | `(float: x, float: y, const Color&: c)` | `void` | One pixel |
| `draw_line` | `(float: x1, float: y1, float: x2, float: y2, const Paint&: p)`<br>`(float: x1, float: y1, float: x2, float: y2, const Color&: c, float: width = 1.0)` | `void` | A line |
| `draw_rect` | `(float: x, float: y, float: w, float: h, const Paint&: p)` | `void` | A rectangle with a paint |
| `fill_rect` | `(float: x, float: y, float: w, float: h, const Color&: c)` | `void` | A filled rectangle |
| `stroke_rect` | `(float: x, float: y, float: w, float: h, const Color&: c, float: width = 1.0)` | `void` | A rectangle outline |
| `draw_rounded_rect` | `(float: x, float: y, float: w, float: h, float: radius, const Paint&: p)` | `void` | A rectangle with round corners |
| `draw_circle` | `(float: cx, float: cy, float: radius, const Paint&: p)` | `void` | A circle with a paint |
| `fill_circle` | `(float: cx, float: cy, float: radius, const Color&: c)` | `void` | A filled circle |
| `stroke_circle` | `(float: cx, float: cy, float: radius, const Color&: c, float: width = 1.0)` | `void` | A circle outline |
| `draw_ellipse` | `(float: cx, float: cy, float: rx, float: ry, const Paint&: p)` | `void` | An ellipse |
| `draw_arc` | `(float: cx, float: cy, float: rx, float: ry, const Paint&: p)` | `void` | Part of an ellipse, from the paint's angles |
| `draw_triangle` | `(float: x1, float: y1, float: x2, float: y2, float: x3, float: y3, const Paint&: p)` | `void` | A triangle |
| `draw_polygon` | `(const std::collections::Vector<Point>&: points, const Paint&: p)` | `void` | A closed shape through points |
| `draw_polyline` | `(const std::collections::Vector<Point>&: points, const Paint&: p, bool: closed = false)` | `void` | Lines through points |
| `draw_path` | `(const Path&: path, const Paint&: p)` | `void` | A `Path` |
| `draw_image` | `(const Image&: img, float: x, float: y)`<br>`(const Image&: img, float: x, float: y, float: w, float: h)` | `void` | An `Image`, at its size or stretched |
| `draw_texture` | `(const Texture&: t, float: x, float: y, float: opacity = 1.0)`<br>`(const Texture&: t, float: x, float: y, float: w, float: h, float: opacity = 1.0)` | `void` | A `Texture` |
| `draw_texture_part` | `(const Texture&: t, float: x, float: y, float: w, float: h, unsigned long int: sx, unsigned long int: sy, unsigned long int: sw, unsigned long int: sh, const Color&: tint = Color(255, 255, 255), float: opacity = 1.0)` | `void` | Part of a texture, tinted |
| `draw_sprite` | `(const Sprite&: s)` | `void` | A `Sprite` |
| `draw_text` | `(float: x, float: y, const string&: s, const TextStyle&: style)`<br>`(float: x, float: y, float: w, float: h, const string&: s, const TextStyle&: style)` | `void` | Text at a point, or wrapped and aligned in a box |
| `measure_text` | `(const string&: s, const TextStyle&: style, unsigned long int: max_width = 0)` | `TextMetrics` | The size text would take |
| `load_font` | `(const string&: file)` | `void` | Makes a font file available by its name |
| `begin_target` | `(const RenderTarget&: target)`<br>`(const RenderTarget&: target, const Color&: clear_color)` | `void` | Sends drawing into a render target, clearing it if a color is given |
| `draw_target` | `(const RenderTarget&: target, float: x, float: y, float: opacity = 1.0)`<br>`(const RenderTarget&: target, float: x, float: y, float: w, float: h, float: opacity = 1.0)` | `void` | Draws a render target like an image |
| `begin_3d` | `(Camera3D&: camera)` | `void` | Starts drawing 3D through a `Camera3D` |
| `end_3d` | `()` | `void` | Goes back to 2D |
| `set_light` | `(const Vec3&: direction)`<br>`(const Vec3&: direction, float: ambient, float: diffuse)` | `void` | A simple sun light |
| `set_lighting` | `(const Lighting&: lighting)` | `void` | A full `Lighting` setup |
| `draw_mesh` | `(const Mesh&: mesh)`<br>`(const Mesh&: mesh, const Material&: material)`<br>`(const Mesh&: mesh, const Transform3D&: t, const Material&: material = Material())` | `void` | A mesh, with a transform and material |
| `draw_model` | `(const Model&: model, const Transform3D&: t = Transform3D())`<br>`(const Animator&: animator, const Transform3D&: t = Transform3D())` | `void` | A `Model`, or an `Animator` playing one |
| `draw_line_3d` | `(const Vec3&: a, const Vec3&: b, const Color&: c, float: width = 1.0, bool: depth_test = true)` | `void` | A line between two points |
| `draw_box_3d` | `(const Vec3&: low, const Vec3&: high, const Color&: c, float: width = 1.0, bool: depth_test = true)` | `void` | The edges of a box |
| `draw_tilemap` | `(const TileMap&: map)`<br>`(const TileMap&: map, float: x, float: y)` | `unsigned long int` | A `TileMap`, through the current camera |

### `std::graphics::Particles` (class)

Fizmo's particle system: emitters with budgets, culling, threads and pooled one-shot effects.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Particles(...)` | `()`<br>`(unsigned long int: budget)` | — | Room for 100,000 particles, or for `budget` |
| `add_emitter` | `(const string&: preset)`<br>`(const string&: preset, const string&: dimension)`<br>`(const string&: preset, const string&: dimension, float: pixels_per_unit)` | `unsigned long int` | An emitter from a preset such as `fire` or `rain`, in 3D or 2D, giving its number |
| `add_emitter_text` | `(const string&: settings)` | `unsigned long int` | An emitter from `key: value` settings text |
| `settings_text` | `(unsigned long int: emitter)` | `string` | An emitter's settings as `key: value` lines |
| `set_setting` | `(unsigned long int: emitter, const string&: key, const string&: value)` | `void` | Changes one setting |
| `setting` | `(unsigned long int: emitter, const string&: key)` | `string` | Reads one setting |
| `set_position` | `(unsigned long int: emitter, float: x, float: y, float: z)`<br>`(unsigned long int: emitter, float: x, float: y)`<br>`(unsigned long int: emitter, const Vec3&: p)` | `void` | Moves an emitter, leaving a trail |
| `teleport` | `(unsigned long int: emitter, float: x, float: y, float: z)` | `void` | Moves an emitter without a trail |
| `set_direction` | `(unsigned long int: emitter, float: x, float: y, float: z)`<br>`(unsigned long int: emitter, const Vec3&: d)` | `void` | Turns the emission axis |
| `set_orientation` | `(unsigned long int: emitter, float: fx, float: fy, float: fz, float: ux, float: uy, float: uz)` | `void` | Sets the forward and up axes |
| `set_angle` | `(unsigned long int: emitter, float: degrees)` | `void` | Turns a 2D emitter |
| `set_velocity` | `(unsigned long int: emitter, float: x, float: y, float: z)` | `void` | The speed handed to new particles |
| `clear_velocity` | `(unsigned long int: emitter)` | `void` | Stops handing on a speed |
| `set_texture` | `(unsigned long int: emitter, const Texture&: t)` | `void` | The particles' texture |
| `play` | `(unsigned long int: emitter)` | `void` | Starts an emitter |
| `stop` | `(unsigned long int: emitter)` | `void` | Stops an emitter; live particles finish |
| `pause` | `(unsigned long int: emitter, bool: paused)` | `void` | Pauses or resumes an emitter |
| `restart` | `(unsigned long int: emitter)` | `void` | Starts an emitter over |
| `burst` | `(unsigned long int: emitter, unsigned long int: count)` | `unsigned long int` | Releases `count` particles at once, giving how many fit |
| `remove` | `(unsigned long int: emitter)` | `void` | Removes an emitter |
| `exists` | `(unsigned long int: emitter)` | `bool` | Whether an emitter exists |
| `playing` | `(unsigned long int: emitter)` | `bool` | Whether an emitter is playing |
| `finished` | `(unsigned long int: emitter)` | `bool` | Whether an emitter and its particles are done |
| `count` | `()`<br>`(unsigned long int: emitter)` | `unsigned long int` | How many particles live, for one emitter or all |
| `emitter_count` | `()` | `unsigned long int` | How many emitters |
| `clear` | `()`<br>`(unsigned long int: emitter)` | `void` | Removes an emitter's particles |
| `add_effect` | `(const string&: preset)`<br>`(const string&: preset, const string&: dimension)`<br>`(const string&: preset, const string&: dimension, float: pixels_per_unit)` | `unsigned long int` | A pooled one-shot effect from a preset |
| `add_effect_text` | `(const string&: settings)` | `unsigned long int` | A one-shot effect from settings text |
| `spawn` | `(unsigned long int: effect, float: x, float: y, float: z)` | `bool` | Fires a one-shot effect in 3D |
| `spawn_2d` | `(unsigned long int: effect, float: x, float: y, float: angle)`<br>`(unsigned long int: effect, float: x, float: y)` | `bool` | Fires a one-shot effect in 2D |
| `set_budget` | `(unsigned long int: budget)` | `void` | The most particles |
| `set_threads` | `(unsigned long int: count)` | `void` | How many threads to use (0 uses every core) |
| `set_origin` | `(float: x, float: y, float: z)` | `void` | Shifts the origin for large worlds |
| `add_ground` | `(float: height)` | `void` | A ground plane particles bounce off |
| `add_plane` | `(float: nx, float: ny, float: nz, float: px, float: py, float: pz)` | `void` | A plane particles bounce off |
| `add_box` | `(float: x0, float: y0, float: z0, float: x1, float: y1, float: z1)` | `void` | A box particles bounce off |
| `add_sphere` | `(float: x, float: y, float: z, float: radius)` | `void` | A sphere particles bounce off |
| `clear_colliders` | `()` | `void` | Removes every collider |
| `step` | `(float: seconds)`<br>`(float: seconds, const Camera3D&: camera)` | `void` | Moves everything on, culling against a 3D camera |
| `step_2d` | `(float: seconds, float: x0, float: y0, float: x1, float: y1)` | `void` | Moves everything on, culling against a visible rectangle |
| `draw` | `(Renderer&: renderer)`<br>`(Renderer&: renderer, const Camera3D&: camera)` | `unsigned long int` | Draws the particles in 3D |
| `draw_2d` | `(Renderer&: renderer)` | `unsigned long int` | Draws the particles in 2D |
| `spawned` | `()` | `unsigned long int` | How many particles were made in the last step |
| `limited` | `()` | `unsigned long int` | How many spawns the budget refused in the last step |
| `step_ms` | `()` | `float` | How long the last step took |
