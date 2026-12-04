# physics

`physics` is Walnut's front end to Fizmo's 3D rigid body engine and its 3D fluids, the same ones Orchard runs on.

```walnut
import module.physics
```

Everything is in the namespace `std::physics`. Numbers cross as `std::hardware_float` (C++ `float`, the same as the physics engine uses) and counts as `unsigned long int` and body numbers as `long int`. Literals and integers pass straight in, and every reading comes back as a `std::hardware_float` that turns into a `short float` or wider without a cast. A `short float` variable needs `static_cast<std::hardware_float>(...)` to go in, or can be declared as a `std::hardware_float` to begin with. Lengths are in metres, times in seconds and angles in radians.

## Contents

1. [A first example](#a-first-example)
2. [The world](#the-world)
3. [Bodies](#bodies)
4. [Surfaces](#surfaces)
5. [Layers, quality and flags](#layers-quality-and-flags)
6. [Queries](#queries)
7. [Joints](#joints)
8. [Cloth and ropes](#cloth-and-ropes)
9. [Contact events](#contact-events)
10. [Fluids](#fluids)
11. [Errors](#errors)

## A first example

```walnut
import module.physics
import module.io

std::physics::World: world;
world.add_ground(0.0);
long int: ball = world.add_sphere(0.0, 3.0, 0.0, 0.5);
for (long int: i = 0l; i < 120l; i += 1l) {
    world.step();
}
std::io::println(world.y(ball));
```

## The world

- **Time:** `step()` moves the world on by the time step (1/60 s unless `set_time_step(seconds)` changes it), and `step_by(seconds)` by any amount.
- **Gravity:** `set_gravity(x, y, z)`.
- **Accuracy:** `set_substeps(count)` and `set_iterations(velocity, position)`.
- **Solver:** `set_solver("classic")` or `set_solver("soft")`. The soft-step solver is steadier with tall stacks and joints at low iteration counts. `set_soft(substeps, contact_hertz, damping, push_speed)` tunes it.
- **Speed:**
  - `set_threads(count)` solves separate piles of bodies at the same time.
  - `set_wide_solver(true)` solves 8 contacts at once.
  - `set_reuse_contacts(true)`, on by default, skips collision tests for pairs that barely moved.
  - `set_broadphase("tree")`, the default, or `set_broadphase("octree")`.
- **Fast movers:** `set_continuous(on, everything)`.
- **Repeatable results:** `set_deterministic(true)` gives the same result on every run and with any number of threads.
- **Large worlds:** `shift_origin(x, y, z)` moves everything by minus that amount, so positions stay small and precise. Or `set_rebase_distance(meters)` and `set_focus(x, y, z)` each frame (usually the player), and the world shifts itself once the focus gets that far out. `origin_x/y/z()` is how far it has shifted in total, so a body's true position is its position plus the origin.
- **Stats:** `body_count()`, `awake_count()`, `pair_count()`, `island_count()`, `layer_rejects()` and `reused_contacts()`.

## Bodies

Every `add_...` gives a body number. The last argument is `"dynamic"` (the default where it's left out), `"static"` or `"kinematic"`.

| Method | Shape |
|---|---|
| `add_box(x, y, z, hx, hy, hz, kind)` | A box with half sizes `hx`, `hy`, `hz` |
| `add_sphere(x, y, z, radius, kind)` | A sphere |
| `add_capsule(x, y, z, half_height, radius, kind)` | An upright capsule |
| `add_cylinder(x, y, z, half_height, radius, kind)` | An upright cylinder |
| `add_cone(x, y, z, half_height, radius, kind)` | An upright cone, point up |
| `add_rounded_box(x, y, z, hx, hy, hz, rounding, kind)` | A box with rounded edges; the half sizes are the outside |
| `add_rounded_box_core(x, y, z, hx, hy, hz, rounding, kind)` | The same, but the half sizes are the flat inner box and the rounding is added on top |
| `add_ground(height)` | A flat static ground |
| `add_terrain(x, y, z, columns, rows, cell, heights)` | A static heightfield; `heights` is `columns × rows` numbers separated by commas |
| `add_mesh(x, y, z, points, triangles, two_sided, kind)` | A triangle mesh; `points` is x,y,z numbers separated by commas and `triangles` is 3 point numbers for each triangle, counted from 0. A one-sided mesh only blocks from the side its triangles face (counter-clockwise when you look at it) |
| `add_hemisphere(x, y, z, radius, kind)` | A solid half sphere, flat face down at the body's position and the dome pointing up |
| `add_sphere_section(x, y, z, radius, polar_min, polar_max, azimuth_min, azimuth_max, inner_radius, kind)` | Part of a sphere. Angles are in degrees: polar goes from 0 at the top to 180 at the bottom, azimuth goes round the up axis from +x (0) towards +z (90). An `inner_radius` above 0 hollows it out (a bowl is polar 90 to 180 with an inner radius). Shapes that aren't convex are made from several convex pieces on one body |

- **Reading:** `x`, `y`, `z`, `vx`, `vy`, `vz`, the rotation as `qx`, `qy`, `qz`, `qw`, and `mass`, each taking the body number.
- **Moving:** `set_position`, `set_velocity`, `set_spin` and `push` (an impulse).
- **Slowing:** `set_damping(body, linear, angular)`, `set_gravity_scale(body, scale)` and `set_speed_caps(body, speed, spin)`.
- **Weight:** bodies start as dense as water (1000 kg/m³). `set_density(body, kg_per_m3)` changes that, and `set_mass(body, kg)` sets the mass directly. A body lighter than a fluid floats in it.
- **Removing:** `remove(body)` and `exists(body)`.

## Surfaces

- `set_friction(body, friction)` and `set_bounce(body, bounce)`.
- `set_rolling_friction(body, amount)` makes balls slow down as they roll, and `set_spinning_friction(body, amount)` makes spinning tops slow down.
- `set_grip(body, x, y, z)` scales friction along the body's own axes, so a wheel can grip one way and slide the other.
- `set_sensor(body, true)` makes it detect touches without being solid.

## Layers, quality and flags

- **Layers:** `set_layer(body, bits)` and `set_mask(body, bits)`. Two bodies collide only when each one's layer is in the other's mask. The check runs first, before any collision work, and a body on layer 0 isn't tested at all. `can_collide(a, b)` checks a pair.
- **Quality:** `set_quality(body, "default", "arcade", "normal", "high" or "ultra")`. `set_iterations_for(body, velocity, position)` overrides it with exact counts, and 0 means automatic.
- **Fast-move checks:** `set_fast_moves(body, "default", "on" or "off")`.
- **Sleep:** `set_sleep(body, speed, spin, delay)` sets how still a body has to be, and for how long, before it sleeps. `awake(body)` and `wake(body)` read and change it.
- **Flags:** `set_flag(body, name, on)` and `flag(body, name)` reach every Fizmo body flag by name:

| Group | Names |
|---|---|
| Forces | `gravity`, `forces`, `torque`, `wind`, `buoyancy`, `magnetism`, `springs`, `force-fields` |
| Motion | `moves`, `turns`, `drag`, `spin-drag`, `speed-cap`, `spin-cap` |
| Impulses | `pushes`, `twists`, `contact-impulses`, `joint-impulses` |
| Locks | `lock-x`, `lock-y`, `lock-z`, `lock-rot-x`, `lock-rot-y`, `lock-rot-z` |
| Collision | `collisions`, `friction`, `bounce`, `contacts`, `sensor-events`, `pre-solve`, `post-solve`, `broadphase`, `bullet`, `speculative`, `ghost` |
| Solver | `islands`, `warm-start`, `correction` |
| Lifetime | `enabled`, `sleep`, `awake`, `auto-disable`, `destroy-sleep`, `destroy-out`, `draggable` |
| Debug and effects | `visible`, `debug`, `show-velocity`, `show-contacts`, `impact-sounds`, `trail`, `impact-particles` |
| Yours | `user-1` to `user-10` |

## Queries

The `layers` argument picks which layers to look at; leave it out, or pass -1, for all of them.

- **Rays:** `raycast(ox, oy, oz, dx, dy, dz, max_distance, layers)` is `true` when it hits. Then `hit_body()`, `hit_distance()`, `hit_x/y/z()` and the surface normal `hit_nx/ny/nz()` describe the hit.
- **Sphere casts:** `sphere_cast(x, y, z, radius, dx, dy, dz, layers)` sweeps a sphere and gives how far along it got, from 0 to 1. The `hit_...` methods describe what it hit.
- **Overlaps:** `overlap_sphere(x, y, z, radius, layers)` and `overlap_box(x, y, z, hx, hy, hz, layers)` give how many bodies they found, and `found(i)` gives each one.

## Joints

`add_joint(kind, a, b, ax, ay, az, dx, dy, dz)` joins body `a` to body `b` at the anchor point `(ax, ay, az)`. Pass -1 for `b` to pin `a` to the world. `(dx, dy, dz)` is the axis for hinges, sliders and cone-twists. `kind` is `"ball"`, `"hinge"`, `"slider"`, `"fixed"`, `"cone-twist"` or `"distance"`.

`add_spring(a, b, ax, ay, az, rest, hertz, damping)` adds a spring from `a`'s centre to the point on `b`.

- **Motors and limits:** `set_motor(joint, on, speed, max_force)` and `set_limits(joint, on, lower, upper)`. A motor's speed is how fast `b` turns or slides relative to `a`.
- **Springy joints:** `set_joint_spring(joint, hertz, damping, target)`.
- **Breaking:** `set_break_force(joint, force, torque)` breaks the joint when it's pulled harder than that, and `joint_broken(joint)` says whether it has.
- **Reading:** `joint_angle(joint)` and `joint_translation(joint)`.
- **Removing:** `remove_joint(joint)`.

## Cloth and ropes

`add_cloth(x, y, z, columns, rows, spacing, mass)` makes a sheet of points starting at `(x, y, z)`, laid out along X and Z. `add_rope(x, y, z, dx, dy, dz, segments, length)` makes a rope in that direction. Both give a cloth number. They're simulated with XPBD in small substeps, collide with bodies (spheres, planes, terrain, meshes and every convex shape, and push dynamic ones back), and follow the world's gravity.

**Resolution.** The more points a cloth has, the more triangles it has and the finer its folds and wrinkles. A sheet of `columns × rows` points has `2 × (columns − 1) × (rows − 1)` triangles.
- `add_cloth_sheet(x, y, z, width, height, columns, rows, mass)` keeps the size and mass the same whatever the resolution, so you can turn the resolution up or down and get the same cloth with more or less detail. Its stiffness is scaled to the spacing, so it hangs and stretches the same at every resolution.
- `add_cloth_triangles(x, y, z, width, height, triangles, mass)` does the same but picks the columns and rows for you to get close to that many triangles with square cells.
- `triangle_count(cloth)`, `cloth_columns(cloth)` and `cloth_rows(cloth)` say what it got.

More points cost more time, roughly in step with the point count.

- **Points:** `point_count(cloth)`, `point_at(cloth, column, row)`, and `point_x/y/z(cloth, point)` for drawing.
- **Holding:** `pin_point` fixes a point where it is, `unpin_point` frees it, and `attach_point(cloth, point, body)` makes it follow a body. Removing the body lets go.
- **Feel:**
  - `set_cloth_stiffness(cloth, stretch, shear, bend)` sets the compliances: 0 is rigid, bigger is softer, and cloth's defaults are 0, 0.001 and 0.001.
  - `set_cloth_air(cloth, drag, lift, wind_x, wind_y, wind_z)` makes it catch the air and blow in the wind.
- **Removing:** `remove_cloth(cloth)`.

## Contact events

After each `step()`, `begin_count()` and `end_count()` give how many touches started and ended, and `begin_a(i)`, `begin_b(i)`, `end_a(i)` and `end_b(i)` give the two bodies. Only bodies with the `contacts` flag (on by default) report them. `set_event_callbacks(false)` skips Fizmo's per-contact callbacks, which the buffers don't need.

## Fluids

A `World` can hold bodies of water, oil, lava and other fluids. They're Fizmo's `FluidWorld3D`, made the first time you add one and stepped by `step()` and `step_by()` just before the bodies, so buoyancy, drag and currents act on every dynamic body in them, and bodies push the fluid back (ripples, wakes and splashes).

```walnut
std::physics::World: world;
world.add_ground(0.0);
long int: pool = world.add_fluid("still", 0.0, 1.0, 0.0, 8.0, 1.0, 8.0, "water", 0.8);
long int: crate = world.add_box(0.0, 3.0, 0.0, 0.5, 0.5, 0.5);
world.set_density(crate, 500.0);
for (long int: i = 0l; i < 600l; i += 1l) {
    world.step();
}
std::io::println(world.y(crate));
```

This prints about `1.6`: the crate floats half under the surface at 1.6.

`add_fluid(level, x, y, z, half_x, half_y, half_z, preset, fill)` fills a box centred on `(x, y, z)` up to `fill` (0 to 1) of its height and gives the fluid's number. `add_fluid(..., fill, cell_size)` sets the size of its cells (and its particles, half that) instead of picking one from the box size; 0 picks.

| Level | Feels like | How it works |
|---|---|---|
| `"blocky"` | Minecraft | Blocks of water that drop and spread a level per block, ticking a few times a second |
| `"still"` | A flat pool | A flat surface that only floats and slows things; almost free |
| `"flowing"` | Modded Minecraft | Each cell holds part of a block and the total is kept exactly, so it drains down holes and evens out |
| `"waves"` | A lake | A height field that flows and carries ripples, with optional swell |
| `"realistic"` | A particle simulation | Particles that pour over walls and splash; the slowest |

The presets are `"water"`, `"sea-water"`, `"oil"`, `"honey"`, `"lava"`, `"mud"` and `"mercury"`. Static bodies inside a `blocky`, `flowing` or `waves` fluid become solid in it. That happens when the fluid is added, and again on the next step when more static bodies are added.

- **Changing it:** `set_fluid(fluid, property, value)` takes `"density"` (kg/m³), `"viscosity"` (Pa·s), `"surface-tension"`, `"drag"`, `"quadratic-drag"`, `"angular-drag"`, `"friction"`, `"bounce"`, `"stiffness"`, `"temperature"`, `"opacity"` or `"wave-height"` (the swell for `waves`, the bob for `still`). `set_fluid_color(fluid, r, g, b)` takes 0 to 1 each, and `set_fluid_current(fluid, x, y, z)` makes it carry things along.
- **Quality:** `set_fluid_quality(0 to 3)` (low, medium, high, ultra; medium to begin with) sets resolution, substeps and particle limits. Set it before adding fluids, since the resolution is picked when a fluid is made. `set_threads` covers fluids too.
- **Removing:** `remove_fluid(fluid)`, `fluid_exists(fluid)`, `fluid_count()` and `fluid_level(fluid)`.
- **Queries at a point:** `fluid_surface(x, y, z)` is the height of the surface over that point, `fluid_depth(x, y, z)` how far below it the point is (negative above it), `fluid_inside(x, y, z)`, and `fluid_velocity_x/y/z(x, y, z)` the flow there. Away from every fluid, the surface and depth are the lowest number a `std::hardware_float` holds. `fluid_volume(fluid)` is how much fluid there is in cubic metres, and `fluid_sleeping(fluid)` says whether it has settled.

**Drawing.** With y up, a fluid's cells and columns start at the low corner of its box.

- **Cells** (`blocky` and `flowing`): `fluid_cells_x/y/z(fluid)` and `fluid_cell_size(fluid)`. `fluid_cell(fluid, i, j, k)` is how full cell `(i, j, k)` is (0 to 1, a little more when squeezed), with `j` going up, and `fluid_solid(fluid, i, j, k)` says whether it's a wall.
- **Columns** (`waves`): `fluid_columns_x/z(fluid)`, `fluid_column_size(fluid)` and `fluid_height(fluid, i, k)`, the height of the surface above the box's floor.
- **Particles** (`realistic`): `fluid_particle_count(fluid)`, `fluid_particle_x/y/z(fluid, i)` and `fluid_particle_radius(fluid)`. Their order changes from step to step.
- **Surface mesh** (`realistic`, `flowing`, `blocky`): a closed water surface to draw instead of the particles. `fluid_mesh_vertex_count(fluid)`, `fluid_mesh_x/y/z(fluid, i)`, `fluid_mesh_normal_x/y/z(fluid, i)`, `fluid_mesh_foam(fluid, i)` (0 to 1, shade splashes white), `fluid_mesh_triangle_count(fluid)` and `fluid_mesh_index(fluid, i)` (three per triangle, counter-clockwise from outside). `fluid_mesh_version(fluid)` changes only when the surface moved, so rebuild your mesh only then. Detached droplets: `fluid_spray_count(fluid)` and `fluid_spray_x/y/z(fluid, i)`.

For 2D fluid sandboxes (falling sand, pouring, painting walls), see [fluids](fluids.md).

## Errors

Bad input throws with a message naming the problem: a body, joint or fluid number that doesn't exist, an unknown flag, kind, quality, solver, fluid level, preset or property name, a size or radius that isn't above 0, a terrain whose height list is the wrong length, or an index out of range.

## Reference

Every public name in `physics`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::physics::World` (class)

A 3D physics world of rigid bodies, joints, cloth, ropes and fluids, using Fizmo's physics engine. Bodies, joints, cloth and fluids are referred to by number.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `World(...)` | `()` | — | An empty world with gravity 9.81 m/s² down and a 1/60 s time step |
| `set_gravity` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z)` | `void` | Sets gravity |
| `set_time_step` | `(std::hardware_float: seconds)` | `void` | The time `step()` moves on by |
| `set_substeps` | `(unsigned long int: count)` | `void` | How many smaller steps each step is split into |
| `set_iterations` | `(unsigned long int: velocity, unsigned long int: position)` | `void` | How many velocity and position solver passes each step makes |
| `set_solver` | `(const string&: kind)` | `void` | `"classic"` or `"soft"`; the soft-step solver is steadier with tall stacks and joints at low iteration counts |
| `set_soft` | `(unsigned long int: substeps, std::hardware_float: contact_hertz, std::hardware_float: damping, std::hardware_float: push_speed)` | `void` | Tunes the soft-step solver: substeps, contact stiffness in hertz, damping and push speed |
| `set_broadphase` | `(const string&: kind)` | `void` | `"tree"` (the default) or `"octree"` |
| `set_threads` | `(unsigned long int: count)` | `void` | Solves separate piles of bodies on that many threads |
| `set_wide_solver` | `(bool: on)` | `void` | Solves 8 contacts at once |
| `set_deterministic` | `(bool: on)` | `void` | Gives the same result on every run and with any number of threads |
| `set_continuous` | `(bool: on, bool: everything)` | `void` | Turns on checks that stop fast bodies passing through things, for bullets only or for `everything` |
| `set_sleeping` | `(bool: on)` | `void` | Lets still bodies sleep, costing nothing until something wakes them |
| `set_reuse_contacts` | `(bool: on)` | `void` | Skips collision tests for pairs that barely moved (on by default) |
| `set_event_callbacks` | `(bool: on)` | `void` | Turns Fizmo's per-contact callbacks on or off; the contact-event buffers don't need them |
| `step` | `()` | `void` | Moves the world on by the time step |
| `step_by` | `(std::hardware_float: seconds)` | `void` | Moves the world on by `seconds` |
| `add_box` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, std::hardware_float: hx, std::hardware_float: hy, std::hardware_float: hz, const string&: kind)`<br>`(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, std::hardware_float: hx, std::hardware_float: hy, std::hardware_float: hz)` | `unsigned long int` | Adds a box with half sizes `hx`, `hy`, `hz` and gives its body number. `kind` is `"dynamic"` (the default), `"static"` or `"kinematic"` |
| `add_sphere` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, std::hardware_float: radius, const string&: kind)`<br>`(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, std::hardware_float: radius)` | `unsigned long int` | Adds a sphere |
| `add_capsule` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, std::hardware_float: half_height, std::hardware_float: radius, const string&: kind)` | `unsigned long int` | Adds an upright capsule |
| `add_cylinder` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, std::hardware_float: half_height, std::hardware_float: radius, const string&: kind)` | `unsigned long int` | Adds an upright cylinder |
| `add_cone` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, std::hardware_float: half_height, std::hardware_float: radius, const string&: kind)` | `unsigned long int` | Adds an upright cone, point up |
| `add_rounded_box` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, std::hardware_float: hx, std::hardware_float: hy, std::hardware_float: hz, std::hardware_float: rounding, const string&: kind)` | `unsigned long int` | Adds a box with rounded edges; the half sizes are the outside |
| `add_rounded_box_core` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, std::hardware_float: hx, std::hardware_float: hy, std::hardware_float: hz, std::hardware_float: rounding, const string&: kind)` | `unsigned long int` | Adds a rounded box whose half sizes are the flat inner box, with the rounding on top |
| `add_ground` | `(std::hardware_float: height)` | `unsigned long int` | Adds a flat static ground at `height` |
| `add_terrain` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, unsigned long int: columns, unsigned long int: rows, std::hardware_float: cell, const string&: heights)` | `unsigned long int` | Adds a static heightfield from `columns × rows` heights separated by commas |
| `add_mesh` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, const string&: points, const string&: triangles, bool: two_sided, const string&: kind)` | `unsigned long int` | Adds a triangle mesh from comma-separated points and triangles; one-sided meshes only block from the side their triangles face |
| `add_hemisphere` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, std::hardware_float: radius, const string&: kind)` | `unsigned long int` | Adds a solid half sphere, flat face down and dome up |
| `add_sphere_section` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, std::hardware_float: radius, std::hardware_float: polar_min, std::hardware_float: polar_max, std::hardware_float: azimuth_min, std::hardware_float: azimuth_max, std::hardware_float: inner_radius, const string&: kind)` | `unsigned long int` | Adds part of a sphere, cut by polar and azimuth angles in degrees, hollowed out by `inner_radius` |
| `remove` | `(unsigned long int: body)` | `void` | Removes a body |
| `exists` | `(unsigned long int: body)` | `bool` | Whether a body number is still in the world |
| `body_count` | `()` | `unsigned long int` | How many bodies there are |
| `x` | `(unsigned long int: body)` | `std::hardware_float` | A body's x position |
| `y` | `(unsigned long int: body)` | `std::hardware_float` | A body's y position |
| `z` | `(unsigned long int: body)` | `std::hardware_float` | A body's z position |
| `vx` | `(unsigned long int: body)` | `std::hardware_float` | A body's x velocity |
| `vy` | `(unsigned long int: body)` | `std::hardware_float` | A body's y velocity |
| `vz` | `(unsigned long int: body)` | `std::hardware_float` | A body's z velocity |
| `qx` | `(unsigned long int: body)` | `std::hardware_float` | The x part of a body's rotation quaternion |
| `qy` | `(unsigned long int: body)` | `std::hardware_float` | The y part of a body's rotation quaternion |
| `qz` | `(unsigned long int: body)` | `std::hardware_float` | The z part of a body's rotation quaternion |
| `qw` | `(unsigned long int: body)` | `std::hardware_float` | The w part of a body's rotation quaternion |
| `mass` | `(unsigned long int: body)` | `std::hardware_float` | A body's mass in kg |
| `set_position` | `(unsigned long int: body, std::hardware_float: x, std::hardware_float: y, std::hardware_float: z)` | `void` | Moves a body |
| `set_velocity` | `(unsigned long int: body, std::hardware_float: x, std::hardware_float: y, std::hardware_float: z)` | `void` | Sets a body's velocity |
| `set_spin` | `(unsigned long int: body, std::hardware_float: x, std::hardware_float: y, std::hardware_float: z)` | `void` | Sets a body's angular velocity |
| `push` | `(unsigned long int: body, std::hardware_float: x, std::hardware_float: y, std::hardware_float: z)` | `void` | Gives a body an impulse |
| `set_damping` | `(unsigned long int: body, std::hardware_float: linear, std::hardware_float: angular)` | `void` | How quickly a body's movement and spin die away |
| `set_gravity_scale` | `(unsigned long int: body, std::hardware_float: scale)` | `void` | How strongly gravity pulls a body (1 is normal) |
| `set_density` | `(unsigned long int: body, std::hardware_float: kg_per_m3)` | `void` | A body's density in kg/m³ (1000, like water, by default) |
| `set_mass` | `(unsigned long int: body, std::hardware_float: kg)` | `void` | A body's mass in kg |
| `set_speed_caps` | `(unsigned long int: body, std::hardware_float: speed, std::hardware_float: spin)` | `void` | The fastest a body may move and spin |
| `set_friction` | `(unsigned long int: body, std::hardware_float: friction)` | `void` | A body's friction |
| `set_bounce` | `(unsigned long int: body, std::hardware_float: bounce)` | `void` | How bouncy a body is |
| `set_rolling_friction` | `(unsigned long int: body, std::hardware_float: friction)` | `void` | Makes balls slow down as they roll |
| `set_spinning_friction` | `(unsigned long int: body, std::hardware_float: friction)` | `void` | Makes spinning bodies slow down |
| `set_grip` | `(unsigned long int: body, std::hardware_float: x, std::hardware_float: y, std::hardware_float: z)` | `void` | Scales friction along the body's own axes, so a wheel can grip one way and slide the other |
| `set_sensor` | `(unsigned long int: body, bool: on)` | `void` | Makes a body detect touches without being solid |
| `set_layer` | `(unsigned long int: body, unsigned long int: layer)` | `void` | The layer bits a body is on. Layer 0 is never tested |
| `set_mask` | `(unsigned long int: body, unsigned long int: mask)` | `void` | The layers a body collides with. Two bodies collide only when each one's layer is in the other's mask |
| `layer` | `(unsigned long int: body)` | `unsigned long int` | A body's layer bits |
| `mask` | `(unsigned long int: body)` | `unsigned long int` | A body's mask bits |
| `can_collide` | `(unsigned long int: a, unsigned long int: b)` | `bool` | Whether the layers and masks let two bodies collide |
| `set_quality` | `(unsigned long int: body, const string&: quality)` | `void` | `"default"`, `"arcade"`, `"normal"`, `"high"` or `"ultra"` solver work for one body |
| `set_iterations_for` | `(unsigned long int: body, unsigned long int: velocity, unsigned long int: position)` | `void` | Exact solver passes for one body, 0 meaning automatic |
| `set_fast_moves` | `(unsigned long int: body, const string&: mode)` | `void` | Fast-move checks for one body: `"default"`, `"on"` or `"off"` |
| `set_sleep` | `(unsigned long int: body, std::hardware_float: speed, std::hardware_float: spin, std::hardware_float: delay)` | `void` | How still a body has to be, and for how long, before it sleeps |
| `awake` | `(unsigned long int: body)` | `bool` | Whether a body is awake |
| `wake` | `(unsigned long int: body)` | `void` | Wakes a body |
| `set_flag` | `(unsigned long int: body, const string&: name, bool: on)` | `void` | Turns a Fizmo body flag on or off by name, such as `"gravity"`, `"lock-x"` or `"user-1"` |
| `flag` | `(unsigned long int: body, const string&: name)` | `bool` | Whether a body flag is on |
| `raycast` | `(std::hardware_float: ox, std::hardware_float: oy, std::hardware_float: oz, std::hardware_float: dx, std::hardware_float: dy, std::hardware_float: dz, std::hardware_float: max_distance, unsigned long int: layers)`<br>`(std::hardware_float: ox, std::hardware_float: oy, std::hardware_float: oz, std::hardware_float: dx, std::hardware_float: dy, std::hardware_float: dz, std::hardware_float: max_distance)` | `bool` | Casts a ray and gives whether it hit; then the `hit_...` methods describe the hit. `layers` picks which layers to look at |
| `hit_body` | `()` | `unsigned long int` | The body the last ray or cast hit |
| `hit_distance` | `()` | `std::hardware_float` | How far along the ray the hit was |
| `hit_x` | `()` | `std::hardware_float` | The hit point's x |
| `hit_y` | `()` | `std::hardware_float` | The hit point's y |
| `hit_z` | `()` | `std::hardware_float` | The hit point's z |
| `hit_nx` | `()` | `std::hardware_float` | The surface normal's x at the hit |
| `hit_ny` | `()` | `std::hardware_float` | The surface normal's y at the hit |
| `hit_nz` | `()` | `std::hardware_float` | The surface normal's z at the hit |
| `overlap_sphere` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, std::hardware_float: radius, unsigned long int: layers)` | `unsigned long int` | How many bodies touch a sphere; `found(i)` gives each one |
| `overlap_box` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, std::hardware_float: hx, std::hardware_float: hy, std::hardware_float: hz, unsigned long int: layers)` | `unsigned long int` | How many bodies touch a box; `found(i)` gives each one |
| `found` | `(unsigned long int: index)` | `unsigned long int` | Body `index` from the last overlap query |
| `sphere_cast` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, std::hardware_float: radius, std::hardware_float: dx, std::hardware_float: dy, std::hardware_float: dz, unsigned long int: layers)` | `std::hardware_float` | Sweeps a sphere along (dx, dy, dz) and gives how far it got, 0 to 1 |
| `add_joint` | `(const string&: kind, unsigned long int: a, unsigned long int: b, std::hardware_float: ax, std::hardware_float: ay, std::hardware_float: az, std::hardware_float: dx, std::hardware_float: dy, std::hardware_float: dz)` | `unsigned long int` | Joins body `a` to body `b` (or the world, with -1) at an anchor point. `kind` is `"ball"`, `"hinge"`, `"slider"`, `"fixed"`, `"cone-twist"` or `"distance"`. Gives the joint number |
| `add_spring` | `(unsigned long int: a, unsigned long int: b, std::hardware_float: ax, std::hardware_float: ay, std::hardware_float: az, std::hardware_float: rest, std::hardware_float: hertz, std::hardware_float: damping)` | `unsigned long int` | Adds a spring from `a`'s centre to a point on `b` |
| `set_motor` | `(unsigned long int: joint, bool: on, std::hardware_float: speed, std::hardware_float: max_force)` | `void` | Drives a joint at `speed` with at most `max_force` |
| `set_limits` | `(unsigned long int: joint, bool: on, std::hardware_float: lower, std::hardware_float: upper)` | `void` | Limits how far a joint turns or slides |
| `set_joint_spring` | `(unsigned long int: joint, std::hardware_float: hertz, std::hardware_float: damping, std::hardware_float: target)` | `void` | Makes a joint springy around `target` |
| `set_break_force` | `(unsigned long int: joint, std::hardware_float: force, std::hardware_float: torque)` | `void` | Breaks the joint when it's pulled harder than that |
| `joint_angle` | `(unsigned long int: joint)` | `std::hardware_float` | A hinge's angle |
| `joint_translation` | `(unsigned long int: joint)` | `std::hardware_float` | A slider's position |
| `joint_broken` | `(unsigned long int: joint)` | `bool` | Whether the joint has broken |
| `remove_joint` | `(unsigned long int: joint)` | `void` | Removes a joint |
| `begin_count` | `()` | `unsigned long int` | How many touches started during the last step |
| `end_count` | `()` | `unsigned long int` | How many touches ended during the last step |
| `begin_a` | `(unsigned long int: index)` | `unsigned long int` | The first body of touch `index` that started |
| `begin_b` | `(unsigned long int: index)` | `unsigned long int` | The second body of touch `index` that started |
| `end_a` | `(unsigned long int: index)` | `unsigned long int` | The first body of touch `index` that ended |
| `end_b` | `(unsigned long int: index)` | `unsigned long int` | The second body of touch `index` that ended |
| `add_cloth` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, unsigned long int: columns, unsigned long int: rows, std::hardware_float: spacing, std::hardware_float: mass)` | `unsigned long int` | Adds a sheet of `columns × rows` points along X and Z and gives the cloth number |
| `add_rope` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, std::hardware_float: dx, std::hardware_float: dy, std::hardware_float: dz, unsigned long int: segments, std::hardware_float: length)` | `unsigned long int` | Adds a rope of `segments` pieces in a direction |
| `add_cloth_sheet` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, std::hardware_float: width, std::hardware_float: height, unsigned long int: columns, unsigned long int: rows, std::hardware_float: mass)` | `unsigned long int` | Adds a cloth of a fixed size and mass at any resolution, with stiffness scaled to match |
| `add_cloth_triangles` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, std::hardware_float: width, std::hardware_float: height, unsigned long int: triangles, std::hardware_float: mass)` | `unsigned long int` | The same, picking columns and rows to get close to that many triangles |
| `triangle_count` | `(unsigned long int: cloth)` | `unsigned long int` | How many triangles a cloth has |
| `cloth_columns` | `(unsigned long int: cloth)` | `unsigned long int` | How many columns of points a cloth has |
| `cloth_rows` | `(unsigned long int: cloth)` | `unsigned long int` | How many rows of points a cloth has |
| `set_cloth_stiffness` | `(unsigned long int: cloth, std::hardware_float: stretch, std::hardware_float: shear, std::hardware_float: bend)` | `void` | The stretch, shear and bend compliances: 0 is rigid, bigger is softer |
| `set_cloth_air` | `(unsigned long int: cloth, std::hardware_float: drag, std::hardware_float: lift, std::hardware_float: wind_x, std::hardware_float: wind_y, std::hardware_float: wind_z)` | `void` | Makes the cloth catch the air with drag and lift, and blow in the wind |
| `pin_point` | `(unsigned long int: cloth, unsigned long int: point)` | `void` | Fixes a point where it is |
| `unpin_point` | `(unsigned long int: cloth, unsigned long int: point)` | `void` | Frees a pinned point |
| `attach_point` | `(unsigned long int: cloth, unsigned long int: point, unsigned long int: body)` | `void` | Makes a point follow a body |
| `point_count` | `(unsigned long int: cloth)` | `unsigned long int` | How many points a cloth has |
| `point_at` | `(unsigned long int: cloth, unsigned long int: column, unsigned long int: row)` | `unsigned long int` | The point at a column and row |
| `point_x` | `(unsigned long int: cloth, unsigned long int: point)` | `std::hardware_float` | A point's x |
| `point_y` | `(unsigned long int: cloth, unsigned long int: point)` | `std::hardware_float` | A point's y |
| `point_z` | `(unsigned long int: cloth, unsigned long int: point)` | `std::hardware_float` | A point's z |
| `remove_cloth` | `(unsigned long int: cloth)` | `void` | Removes a cloth or rope |
| `set_rebase_distance` | `(std::hardware_float: meters)` | `void` | How far the focus may get from the origin before the world shifts itself |
| `set_focus` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z)` | `void` | The point to keep near the origin, usually the player, set each frame |
| `origin_x` | `()` | `std::hardware_float` | How far the world has shifted in x; a body's true position is its position plus the origin |
| `origin_y` | `()` | `std::hardware_float` | How far the world has shifted in y |
| `origin_z` | `()` | `std::hardware_float` | How far the world has shifted in z |
| `shift_origin` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z)` | `void` | Moves everything by minus that amount, so positions stay small and precise |
| `awake_count` | `()` | `unsigned long int` | How many bodies are awake |
| `pair_count` | `()` | `unsigned long int` | How many pairs of bodies are being tested |
| `island_count` | `()` | `unsigned long int` | How many separate piles of bodies there are |
| `layer_rejects` | `()` | `unsigned long int` | How many pairs the layer check skipped |
| `reused_contacts` | `()` | `unsigned long int` | How many contacts were reused instead of tested again |
| `add_fluid` | `(const string&: level, std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, std::hardware_float: half_x, std::hardware_float: half_y, std::hardware_float: half_z, const string&: preset, std::hardware_float: fill, std::hardware_float: cell_size)`<br>`(const string&: level, std::hardware_float: x, std::hardware_float: y, std::hardware_float: z, std::hardware_float: half_x, std::hardware_float: half_y, std::hardware_float: half_z, const string&: preset, std::hardware_float: fill)` | `unsigned long int` | Adds a fluid filling a box to `fill` of its height and gives its number. `level` is `"blocky"`, `"still"`, `"flowing"`, `"waves"` or `"realistic"`; `preset` is `"water"`, `"oil"`, `"lava"` and so on |
| `set_fluid` | `(unsigned long int: fluid, const string&: property, std::hardware_float: value)` | `void` | Sets a fluid property such as `"density"`, `"viscosity"` or `"wave-height"` |
| `set_fluid_color` | `(unsigned long int: fluid, std::hardware_float: r, std::hardware_float: g, std::hardware_float: b)` | `void` | A fluid's color, 0 to 1 per channel |
| `set_fluid_current` | `(unsigned long int: fluid, std::hardware_float: x, std::hardware_float: y, std::hardware_float: z)` | `void` | Makes a fluid carry things along |
| `set_fluid_quality` | `(unsigned long int: quality)` | `void` | 0 to 3 (low to ultra): resolution, substeps and particle limits for fluids added later |
| `remove_fluid` | `(unsigned long int: fluid)` | `void` | Removes a fluid |
| `fluid_exists` | `(unsigned long int: fluid)` | `bool` | Whether a fluid number is still in the world |
| `fluid_count` | `()` | `unsigned long int` | How many fluids there are |
| `fluid_level` | `(unsigned long int: fluid)` | `string` | A fluid's level name |
| `fluid_surface` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z)` | `std::hardware_float` | The height of the surface over a point |
| `fluid_depth` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z)` | `std::hardware_float` | How far below the surface a point is, negative above it |
| `fluid_inside` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z)` | `bool` | Whether a point is in a fluid |
| `fluid_velocity_x` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z)` | `std::hardware_float` | The flow's x speed at a point |
| `fluid_velocity_y` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z)` | `std::hardware_float` | The flow's y speed at a point |
| `fluid_velocity_z` | `(std::hardware_float: x, std::hardware_float: y, std::hardware_float: z)` | `std::hardware_float` | The flow's z speed at a point |
| `fluid_volume` | `(unsigned long int: fluid)` | `std::hardware_float` | How much fluid there is, in cubic metres |
| `fluid_sleeping` | `(unsigned long int: fluid)` | `bool` | Whether a fluid has settled |
| `fluid_particle_count` | `(unsigned long int: fluid)` | `unsigned long int` | How many particles a `realistic` fluid has |
| `fluid_particle_x` | `(unsigned long int: fluid, unsigned long int: index)` | `std::hardware_float` | Particle `index`'s x. The order changes from step to step |
| `fluid_particle_y` | `(unsigned long int: fluid, unsigned long int: index)` | `std::hardware_float` | Particle `index`'s y |
| `fluid_particle_z` | `(unsigned long int: fluid, unsigned long int: index)` | `std::hardware_float` | Particle `index`'s z |
| `fluid_particle_radius` | `(unsigned long int: fluid)` | `std::hardware_float` | The particle radius |
| `fluid_mesh_vertex_count` | `(unsigned long int: fluid)` | `unsigned long int` | How many vertices the surface mesh has |
| `fluid_mesh_triangle_count` | `(unsigned long int: fluid)` | `unsigned long int` | How many triangles the surface mesh has |
| `fluid_mesh_x` | `(unsigned long int: fluid, unsigned long int: index)` | `std::hardware_float` | Vertex `index`'s x |
| `fluid_mesh_y` | `(unsigned long int: fluid, unsigned long int: index)` | `std::hardware_float` | Vertex `index`'s y |
| `fluid_mesh_z` | `(unsigned long int: fluid, unsigned long int: index)` | `std::hardware_float` | Vertex `index`'s z |
| `fluid_mesh_normal_x` | `(unsigned long int: fluid, unsigned long int: index)` | `std::hardware_float` | Vertex `index`'s normal x |
| `fluid_mesh_normal_y` | `(unsigned long int: fluid, unsigned long int: index)` | `std::hardware_float` | Vertex `index`'s normal y |
| `fluid_mesh_normal_z` | `(unsigned long int: fluid, unsigned long int: index)` | `std::hardware_float` | Vertex `index`'s normal z |
| `fluid_mesh_foam` | `(unsigned long int: fluid, unsigned long int: index)` | `std::hardware_float` | How foamy vertex `index` is, 0 to 1, for shading splashes white |
| `fluid_mesh_index` | `(unsigned long int: fluid, unsigned long int: index)` | `unsigned long int` | Index `index` of the triangle list, three per triangle, counter-clockwise from outside |
| `fluid_mesh_version` | `(unsigned long int: fluid)` | `unsigned long int` | A number that changes whenever the mesh is rebuilt |
| `fluid_spray_count` | `(unsigned long int: fluid)` | `unsigned long int` | How many spray droplets there are |
| `fluid_spray_x` | `(unsigned long int: fluid, unsigned long int: index)` | `std::hardware_float` | Droplet `index`'s x |
| `fluid_spray_y` | `(unsigned long int: fluid, unsigned long int: index)` | `std::hardware_float` | Droplet `index`'s y |
| `fluid_spray_z` | `(unsigned long int: fluid, unsigned long int: index)` | `std::hardware_float` | Droplet `index`'s z |
| `fluid_cells_x` | `(unsigned long int: fluid)` | `unsigned long int` | How many cells across (`blocky` and `flowing`) |
| `fluid_cells_y` | `(unsigned long int: fluid)` | `unsigned long int` | How many cells up |
| `fluid_cells_z` | `(unsigned long int: fluid)` | `unsigned long int` | How many cells deep |
| `fluid_cell_size` | `(unsigned long int: fluid)` | `std::hardware_float` | The width of a cell |
| `fluid_cell` | `(unsigned long int: fluid, unsigned long int: i, unsigned long int: j, unsigned long int: k)` | `std::hardware_float` | How full cell (i, j, k) is, 0 to 1, with `j` going up |
| `fluid_solid` | `(unsigned long int: fluid, unsigned long int: i, unsigned long int: j, unsigned long int: k)` | `bool` | Whether cell (i, j, k) is a wall |
| `fluid_columns_x` | `(unsigned long int: fluid)` | `unsigned long int` | How many columns across (`waves`) |
| `fluid_columns_z` | `(unsigned long int: fluid)` | `unsigned long int` | How many columns deep (`waves`) |
| `fluid_column_size` | `(unsigned long int: fluid)` | `std::hardware_float` | The width of a column |
| `fluid_height` | `(unsigned long int: fluid, unsigned long int: i, unsigned long int: k)` | `std::hardware_float` | The surface height of column (i, k) above the box's floor |
