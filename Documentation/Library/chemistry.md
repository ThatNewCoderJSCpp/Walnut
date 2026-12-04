# chemistry

`chemistry` is Walnut's front end to Fizmo's chemistry component: the periodic table and isotopes, formulas, naming, reactions (balancing and predicting products), molecules and Lewis structures, ionic and metallic crystals, phase diagrams, gases, orbitals, units and an equation solver. It's the same code Sapling's chemistry section runs on.

```walnut
import module.chemistry
```

Everything is in the namespace `std::chemistry`. Numbers cross as `short float` (C++ `double`) and counts and indexes as `unsigned long int`. Energies are in kJ/mol unless they say otherwise, lengths in picometres, temperatures in kelvin and pressures in pascals.

## Contents

1. [Elements](#elements)
2. [Formulas and names](#formulas-and-names)
3. [Polyatomic ions](#polyatomic-ions)
4. [Reactions](#reactions)
5. [Molecules](#molecules)
6. [Bonds](#bonds)
7. [Crystals and alloys](#crystals-and-alloys)
8. [Phases and gases](#phases-and-gases)
9. [Orbitals](#orbitals)
10. [Units](#units)
11. [Solving equations](#solving-equations)
12. [Stoichiometry and acids](#stoichiometry-and-acids)
13. [Errors](#errors)

## Elements

```walnut
import module.chemistry
import module.io

function main() -> int {
    const auto: fe = std::chemistry::element("Fe");
    std::io::println(`${fe.name()}: Z = ${fe.atomic_number()}, ${fe.molar_mass()} g/mol, ${fe.electron_configuration()}`);
    std::io::println(`first ionization energy ${fe.ionization_energy(1l)} eV, electronegativity ${fe.electronegativity()}`);
    return 0;
} end function main
```

`element(symbol_or_name)` and `element(atomic_number)` give an `Element` (also `Element("Fe")`, `Element(26l)`). It has:

| Group | Methods |
|---|---|
| Identity | `atomic_number`, `symbol`, `name`, `group`, `period`, `block`, `category`, `classification`, `is_metal`, `is_metalloid`, `is_nonmetal`, `is_noble_gas`, `is_stable` |
| Mass | `molar_mass` (CIAAW; the most stable isotope for radioactive elements), `molar_mass_uncertainty`, `mass_number`, `neutrons` |
| Electrons | `electron_configuration` (noble-gas form), `full_electron_configuration`, `valence_electrons`, `unpaired_electrons`, `ionization_energy(n)` (eV), `ionization_energy_count`, `electron_affinity` (eV), `electronegativity` (Pauling) |
| Oxidation | `most_common_oxidation_state`, `oxidation_states` (like `"-2 +2 +3* +6"`, `*` marks common ones) |
| Size | `covalent_radius`, `atomic_radius`, `van_der_waals_radius`, `metallic_radius`, `ionic_radius(charge, coordination)` (pm) |
| Bulk | `melting_point`, `boiling_point` (K), `density` (g/cm³), `atomization_enthalpy` (kJ/mol), `standard_state`, `crystal_structure` |
| Isotopes | `isotope_count`, `isotope_mass_number(i)`, `isotope_mass(i)` (u), `isotope_abundance(i)`, `isotope_half_life(i)` (s), `isotope_is_stable(i)` |

`element_count()` is 118.

## Formulas and names

`Formula("Ca(NO3)2")` parses a formula (groups, hydrates like `CuSO4*5H2O`, charges like `SO4^2-`, phases like `(aq)`). It has `molar_mass`, `charge`, `atom_count`, `element_count`, `count(symbol)`, `mass_percent(symbol)`, `electrons`, `degree_of_unsaturation`, `is_ion`, `is_organic`, `phase`, `to_string` (as typed), `unicode` (with subscripts), `hill`, `flat` (no groups), `empirical`, `name`, `moles(grams)` and `grams(moles)`. `molar_mass(formula)` is a shortcut.

| Function | |
|---|---|
| `name_of(formula)` | `"Fe2O3"` → `"iron(III) oxide"`, `"CuSO4*5H2O"` → `"copper(II) sulfate pentahydrate"`, `"N2O5"` → `"dinitrogen pentoxide"`, `"HCl(aq)"` → `"hydrochloric acid"`, `"C3H8"` → `"propane"`, `"C6H12O6"` → `"glucose"` |
| `kind_of(formula)` | `"ionic compound"`, `"acid"`, `"binary molecular compound"`, `"organic compound"`, `"carbohydrate"`, ... |
| `formula_of(name)` | the reverse: `"aluminum sulfate"` → `"Al2(SO4)3"`, `"ferric chloride"` → `"FeCl3"`, `"sulfuric acid"` → `"H2SO4"`, `"methyl ethanoate"` → `"CH3COOCH3"` |

Ionic names use Stock numerals for metals with more than one common charge; classical names (ferric, cuprous, ...) are understood when reading names.

## Polyatomic ions

Fizmo keeps a table of over 150 polyatomic ions: cations (hydronium, ammonium, mercury(I), nitronium, uranyl, ...), oxyanions of every common family, organic anions, metal oxyanions and common complex ions. Each has a name, other names, its parent acid and a structure (SMILES).

```walnut
for (unsigned long int: i = 0; i < std::chemistry::polyatomic_ion_count(); ++i) {
    std::io::println(`${std::chemistry::polyatomic_ion_formula(i)}  ${std::chemistry::polyatomic_ion_name(i)}`);
}
```

| Function | |
|---|---|
| `polyatomic_ion_count()`, `polyatomic_ion_name(i)`, `polyatomic_ion_formula(i)`, `polyatomic_ion_charge(i)`, `polyatomic_ion_category(i)`, `polyatomic_ion_structure(i)`, `polyatomic_ion_acid(i)` | the table |
| `find_polyatomic_ion(name_or_formula)` | its index, or `std::npos` |
| `ion_name(text)`, `ion_charge(text)` | reads `"Fe3+"`, `"SO42-"`, `"SO4^2-"`, `"iron(III)"`, `"sulfate"` |
| `ionic_formula(cation, anion)` | `ionic_formula("Al3+", "sulfate")` is `"Al2(SO4)3"` |
| `solubility(formula)` | `"soluble"`, `"slightly soluble"`, `"insoluble"` or `"reacts with water"`, from the solubility rules |

## Reactions

```walnut
std::io::println(std::chemistry::balance("Fe + O2 -> Fe2O3"));
std::io::println(std::chemistry::predict("AgNO3(aq) + NaCl(aq)"));
```

`balance(equation)` returns the balanced equation. `predict(reactants)` takes only the left side and works out the products from the reaction rules: combustion, synthesis, decomposition, single replacement (activity series and halogen reactivity), double replacement (solubility rules, gas and water formation), neutralization, oxides with water, acid ionization, esterification. Reversible reactions get `<=>`.

`Prediction("Zn + CuSO4")` gives the details: `ok`, `no_reaction`, `equation`, `unicode`, `kind`, `explanation`, `net_ionic`, `complete_ionic`, `spectators` and `notes`.

`Reaction("CH4 + O2 -> CO2 + H2O")` has `balance`, `is_balanced`, `is_reversible`, `is_redox`, `type`, `reactant_count`, `product_count`, `reactant(i)`, `product(i)`, `reactant_coefficient(i)`, `product_coefficient(i)`, `has_thermo_data`, `delta_h(T)`, `delta_s(T)`, `delta_g(T)` (J/mol), `equilibrium_constant(T)`, `electrons_transferred`, `net_ionic`, `complete_ionic`, `to_string` and `unicode`.

## Molecules

A `Molecule` is a graph of atoms and bonds. Build one atom by atom, or from SMILES:

```walnut
std::chemistry::Molecule: m;
const long int: c = m.add_atom("C");
const long int: o = m.add_atom("O");
m.add_bond(c, o, 2l);
m.add_hydrogens();
std::io::println(`${m.formula()} ${m.name()}`);

auto: benzene = std::chemistry::Molecule::from_smiles("c1ccccc1");
std::io::println(`resonance structures: ${benzene.resonance_count(0l)}`);
```

| Method | |
|---|---|
| `add_atom(symbol)`, `add_bond(a, b, order)` (1, 2, 3 or 4 for aromatic), `add_hydrogens()`, `set_formal_charge(atom, q)`, `set_position(atom, x, y, z)` | building |
| `atom_count`, `bond_count`, `atom_symbol(i)`, `formal_charge(i)`, `x(i)`, `y(i)`, `z(i)`, `bond_atom_a(i)`, `bond_atom_b(i)`, `bond_order(i)`, `bond_length(i)`, `bond_energy(i)` | reading |
| `lone_pairs(i)`, `geometry_at(i)`, `hybridization_at(i)` | VSEPR at an atom |
| `fix_lewis_structure(charge)` | picks the bond orders and formal charges with the lowest formal charges (the textbook Lewis structure) |
| `resonance_count(charge)` | how many equivalent best Lewis structures there are |
| `layout_2d()`, `layout_3d()` | coordinates in pm; 3D uses VSEPR electron domains |
| `formula`, `name`, `charge`, `molar_mass`, `ring_count`, `is_valid`, `total_bond_energy`, `estimated_enthalpy_of_formation`, `dipole_moment` (D), `is_polar` | the molecule |

## Bonds

`bond_energy(a, b, order = 1)` (kJ/mol) and `bond_length(a, b, order = 1)` (pm) use tables of average bond energies and lengths, falling back to Pauling's equation and covalent radii. `ionic_character(a, b)` is the fraction of ionic character from the electronegativity difference. `vsepr_shape(bonded, lone_pairs)` names the shape (`vsepr_shape(2l, 2l)` is `"bent"`).

`bond_dissociation_gibbs(a, b, order, T, P)` is ΔG for breaking the bond into gas-phase atoms at T and P (kJ/mol), and `bond_fraction_broken(a, b, order, T, P)` is the equilibrium fraction broken, from statistical mechanics (translational, rotational and electronic entropy).

## Crystals and alloys

`IonicCrystal("Na", "Cl")` (or ions: `IonicCrystal("NH4+", "NO3-")`) picks charges, the formula and a crystal structure (measured structures for common compounds, radius-ratio rules otherwise) and computes `lattice_energy` (Born–Haber when the data exists, then Born–Landé, then Kapustinskii), `born_lande`, `born_mayer`, `kapustinskii`, `born_haber`, `lattice_constant` (pm), `density` (g/cm³), `radius_ratio`, `cation_coordination`, `anion_coordination`, `percent_ionic`, `solubility`, plus `structure`, `structure_reason` and `steps` (how the ions form).

`Metal("Cu:0.7, Zn:0.3")` is a pure metal or an alloy given by atom fractions. It has `name` (brass, bronze, steel, sterling silver, solder, ...), `formula`, `structure`, `type` (substitutional or interstitial solid solution, amalgam, ...), `lattice_constant` (Vegard's law), `density`, `packing_fraction`, `coordination`, `fermi_energy` (eV, free-electron model), `melting_point` and `valence_electrons_per_atom`. `notes` lists the Hume-Rothery results.

## Phases and gases

`PhaseDiagram("water")` (any name or formula Fizmo knows, or an estimate from structure for unknown molecules) has `phase_at(T, P)`, `describe(T, P)`, `vapor_pressure(T)`, `sublimation_pressure(T)`, `melting_pressure(T)`, `boiling_temperature(P)`, `melting_temperature(P)`, `triple_temperature`, `triple_pressure`, `critical_temperature`, `critical_pressure` and `notes` (which values were estimated).

`Gas(model, substance)` is an equation of state for a substance: model is any of `"ideal gas"`, `"van der Waals"`, `"Redlich-Kwong"`, `"Soave-Redlich-Kwong"`, `"Peng-Robinson"`, `"Lee-Kesler"` and the rest of Fizmo's list. It has `pressure(T, molar_volume)`, `molar_volume(T, P)`, `compressibility(T, P)`, `fugacity_coefficient(T, P)`, `saturation_pressure(T)` and `phase(T, P)`. Molar volumes are in m³/mol.

## Orbitals

`radial_probability(n, l, z_eff, r_pm)` is the radial probability density r²R² per pm for a hydrogen-like orbital with effective nuclear charge `z_eff`. `effective_nuclear_charge(element, n, l)` uses Slater's rules, `most_probable_radius(n, l, z_eff)` is the peak in pm, and `orbital_name(n, l, m)` names a real orbital (`orbital_name(3l, 2l, 2l)` is `"3d_x²-y²"`).

## Units

`convert(value, from, to)` converts between any two units of the same kind: temperatures (`"K"`, `"C"`, `"F"`, `"R"`), pressures (`"Pa"`, `"kPa"`, `"bar"`, `"atm"`, `"torr"`, `"mmHg"`, `"psi"`, ...), masses, volumes, amounts (`"mol"`, `"particles"`), energies, molar energies (`"kJ/mol"`, `"kcal/mol"`, `"eV"`, `"cm-1"`), lengths (`"pm"`, `"A"`), concentrations (`"M"`, `"mM"`), densities, specific and molar volumes, heat capacities and more. `units_for(kind)` lists the units of a kind, comma separated (`units_for("pressure")`).

## Solving equations

`solve(equation, knowns, unknown, unit)` solves one of Fizmo's chemistry equations for whichever variable you leave out. The knowns are `name = value unit` pairs separated by `;`, in any units of the right kind:

```walnut
const short float: v = std::chemistry::solve("ideal_gas", "P = 1 atm; n = 1 mol; T = 0 C", "V", "L");
const short float: t = std::chemistry::solve("gibbs", "dG = 0 kJ/mol; dH = -92.2 kJ/mol; dS = -198.7 J/(mol*K)", "T", "C");
```

`equation_ids()` lists them (comma separated). They cover gas laws (ideal, combined, Boyle, Charles, Gay-Lussac, Avogadro, density, van der Waals, Dalton, Graham, RMS speed), stoichiometry (moles from mass, particles, percent yield, density), solutions (molarity, dilution, molality, mass percent, mole fraction, ppm, osmotic pressure, boiling and freezing point changes, Raoult, Henry), acids and bases (pH, pOH, pK_w, weak acid and base, Henderson–Hasselbalch, pK_a, titration), thermochemistry (q = mcΔT, phase changes, ΔG = ΔH − TΔS, ΔG° and K, ΔG and Q, van 't Hoff, Clausius–Clapeyron), kinetics (Arrhenius, zero, first and second order, half-life, radioactive decay), electrochemistry (cell potential, Nernst, ΔG = −nFE, Faraday's law, E° and K) and light (photon energy, wavelength and frequency, de Broglie, Rydberg).

## Stoichiometry and acids

`theoretical_yield(equation, knowns, target, unit)` balances the equation, turns the given amounts into moles, finds the limiting reactant and gives how much of `target` forms (or is used up). `limiting_reactant(equation, knowns)` names the limiting reactant.

```walnut
const short float: g = std::chemistry::theoretical_yield("N2 + H2 -> NH3", "N2 = 28 g; H2 = 10 g", "NH3", "g");
```

`strong_acid_ph(c)`, `weak_acid_ph(c, ka)`, `strong_base_ph(c)`, `weak_base_ph(c, kb)` and `buffer_ph(pka, base, acid)` take concentrations in mol/L.

## Errors

Bad input (an unknown element, a formula that doesn't parse, an equation that can't be balanced, a unit of the wrong kind) is a runtime error with a message saying what was wrong.

## Reference

Every public name in `chemistry`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::chemistry`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `element_count` | `()` | `unsigned long int` | How many elements the periodic table has |
| `element` | `(const string&: symbol_or_name)`<br>`(unsigned long int: atomic_number)` | `Element` | An element by symbol, name or atomic number |
| `molar_mass` | `(const string&: formula)` | `short float` | The molar mass of a formula in g/mol |
| `name_of` | `(const string&: formula)` | `string` | The name of a formula, such as `"Fe2O3"` → `"iron(III) oxide"` |
| `kind_of` | `(const string&: formula)` | `string` | What kind of compound a formula is, such as `"ionic compound"` or `"acid"` |
| `formula_of` | `(const string&: name)` | `string` | The formula for a name, such as `"sulfuric acid"` → `"H2SO4"` |
| `balance` | `(const string&: equation)` | `string` | The balanced equation |
| `predict` | `(const string&: reactants)` | `string` | The products of the reactants, worked out from the reaction rules, as a balanced equation |
| `polyatomic_ion_count` | `()` | `unsigned long int` | How many polyatomic ions the table has (over 150) |
| `polyatomic_ion_name` | `(unsigned long int: i)` | `string` | Ion `i`'s name |
| `polyatomic_ion_formula` | `(unsigned long int: i)` | `string` | Ion `i`'s formula |
| `polyatomic_ion_charge` | `(unsigned long int: i)` | `long int` | Ion `i`'s charge |
| `polyatomic_ion_category` | `(unsigned long int: i)` | `string` | Ion `i`'s category, such as an oxyanion family |
| `polyatomic_ion_structure` | `(unsigned long int: i)` | `string` | Ion `i`'s structure as SMILES |
| `polyatomic_ion_acid` | `(unsigned long int: i)` | `string` | The acid ion `i` comes from |
| `find_polyatomic_ion` | `(const string&: name_or_formula)` | `unsigned long int` | An ion's index by name or formula, or `std::npos` |
| `ion_name` | `(const string&: ion)` | `string` | The name of an ion written as `"Fe3+"`, `"SO4^2-"` or `"iron(III)"` |
| `ion_charge` | `(const string&: ion)` | `long int` | The charge of an ion written the same ways |
| `ionic_formula` | `(const string&: cation, const string&: anion)` | `string` | The formula of the compound of a cation and an anion, such as `"Al2(SO4)3"` |
| `solubility` | `(const string&: formula)` | `string` | `"soluble"`, `"slightly soluble"`, `"insoluble"` or `"reacts with water"`, from the solubility rules |
| `bond_energy` | `(const string&: a, const string&: b, unsigned long int: order)`<br>`(const string&: a, const string&: b)` | `short float` | The average bond energy in kJ/mol between two elements, single by default |
| `bond_length` | `(const string&: a, const string&: b, unsigned long int: order)`<br>`(const string&: a, const string&: b)` | `short float` | The average bond length in pm, single by default |
| `ionic_character` | `(const string&: a, const string&: b)` | `short float` | The fraction of ionic character from the electronegativity difference |
| `vsepr_shape` | `(unsigned long int: bonded, unsigned long int: lone_pairs)` | `string` | The VSEPR shape's name, such as `"bent"` |
| `convert` | `(short float: value, const string&: from_unit, const string&: to_unit)` | `short float` | Converts a value between two units of the same kind, such as `"atm"` to `"kPa"` |
| `units_for` | `(const string&: dimension)` | `string` | The unit names a dimension accepts |
| `radial_probability` | `(unsigned long int: n, unsigned long int: l, short float: z_eff, short float: r_pm)` | `short float` | The radial probability density r²R² per pm of a hydrogen-like orbital |
| `effective_nuclear_charge` | `(const string&: element, unsigned long int: n, unsigned long int: l)` | `short float` | The effective nuclear charge by Slater's rules |
| `orbital_name` | `(unsigned long int: n, unsigned long int: l, long int: m)` | `string` | The name of a real orbital, such as `"3d_x²-y²"` |
| `most_probable_radius` | `(unsigned long int: n, unsigned long int: l, short float: z_eff)` | `short float` | The radius in pm where an orbital's radial probability peaks |
| `solve` | `(const string&: equation, const string&: knowns, const string&: unknown, const string&: unit)` | `short float` | Solves one of the chemistry equations for `unknown`, in `unit`, from `name = value unit` knowns separated by `;` |
| `equation_ids` | `()` | `string` | The names of every equation `solve` knows, separated by commas |
| `theoretical_yield` | `(const string&: equation, const string&: knowns, const string&: target, const string&: unit)` | `short float` | How much of `target` forms (or is used up), after finding the limiting reactant |
| `limiting_reactant` | `(const string&: equation, const string&: knowns)` | `string` | The limiting reactant, from the given amounts |
| `strong_acid_ph` | `(short float: concentration)` | `short float` | The pH of a strong acid at a concentration in mol/L |
| `weak_acid_ph` | `(short float: concentration, short float: ka)` | `short float` | The pH of a weak acid from its concentration and Ka |
| `strong_base_ph` | `(short float: concentration)` | `short float` | The pH of a strong base |
| `weak_base_ph` | `(short float: concentration, short float: kb)` | `short float` | The pH of a weak base from its concentration and Kb |
| `buffer_ph` | `(short float: pka, short float: base_concentration, short float: acid_concentration)` | `short float` | The pH of a buffer by Henderson–Hasselbalch |
| `bond_dissociation_gibbs` | `(const string&: a, const string&: b, unsigned long int: order, short float: temperature, short float: pressure)` | `short float` | ΔG in kJ/mol for breaking a bond into gas-phase atoms at a temperature and pressure |
| `bond_fraction_broken` | `(const string&: a, const string&: b, unsigned long int: order, short float: temperature, short float: pressure)` | `short float` | The equilibrium fraction of bonds broken at a temperature and pressure |

### `std::chemistry::Element` (class)

One element of the periodic table and its data.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Element(...)` | `()`<br>`(unsigned long int: atomic_number)`<br>`(const string&: symbol_or_name)` | — | No element, or the element with that atomic number, symbol or name |
| `atomic_number` | `()` | `unsigned long int` | The atomic number |
| `symbol` | `()` | `string` | The symbol, such as `"Fe"` |
| `name` | `()` | `string` | The name |
| `group` | `()` | `unsigned long int` | The group, 1 to 18 |
| `period` | `()` | `unsigned long int` | The period, 1 to 7 |
| `block` | `()` | `string` | `"s"`, `"p"`, `"d"` or `"f"` |
| `category` | `()` | `string` | The category, such as `"transition metal"` |
| `classification` | `()` | `string` | Metal, metalloid or nonmetal |
| `is_metal` | `()` | `bool` | Whether it's a metal |
| `is_metalloid` | `()` | `bool` | Whether it's a metalloid |
| `is_nonmetal` | `()` | `bool` | Whether it's a nonmetal |
| `is_stable` | `()` | `bool` | Whether it has a stable isotope |
| `is_noble_gas` | `()` | `bool` | Whether it's a noble gas |
| `molar_mass` | `()` | `short float` | The standard atomic weight in g/mol (the most stable isotope's mass for radioactive elements) |
| `molar_mass_uncertainty` | `()` | `short float` | The uncertainty of the atomic weight |
| `mass_number` | `()` | `unsigned long int` | The mass number of the most common isotope |
| `neutrons` | `()` | `unsigned long int` | The neutrons in that isotope |
| `electronegativity` | `()` | `short float` | The Pauling electronegativity |
| `electron_affinity` | `()` | `short float` | The electron affinity in eV |
| `ionization_energy` | `(unsigned long int: n)` | `short float` | The `n`th ionization energy in eV |
| `ionization_energy_count` | `()` | `unsigned long int` | How many ionization energies are known |
| `covalent_radius` | `()` | `short float` | The covalent radius in pm |
| `atomic_radius` | `()` | `short float` | The atomic radius in pm |
| `van_der_waals_radius` | `()` | `short float` | The van der Waals radius in pm |
| `metallic_radius` | `()` | `short float` | The metallic radius in pm |
| `ionic_radius` | `(long int: charge, unsigned long int: coordination)` | `short float` | The ionic radius in pm for a charge and coordination number |
| `melting_point` | `()` | `short float` | The melting point in K |
| `boiling_point` | `()` | `short float` | The boiling point in K |
| `density` | `()` | `short float` | The density in g/cm³ |
| `atomization_enthalpy` | `()` | `short float` | The enthalpy of atomization in kJ/mol |
| `standard_state` | `()` | `string` | Solid, liquid or gas at standard conditions |
| `electron_configuration` | `()` | `string` | The electron configuration in noble-gas form |
| `full_electron_configuration` | `()` | `string` | The full electron configuration |
| `valence_electrons` | `()` | `unsigned long int` | How many valence electrons |
| `unpaired_electrons` | `()` | `unsigned long int` | How many unpaired electrons |
| `most_common_oxidation_state` | `()` | `long int` | The most common oxidation state |
| `oxidation_states` | `()` | `string` | Every oxidation state, such as `"-2 +2 +3* +6"`, with `*` marking common ones |
| `crystal_structure` | `()` | `string` | The crystal structure of the solid |
| `isotope_count` | `()` | `unsigned long int` | How many isotopes are known |
| `isotope_mass_number` | `(unsigned long int: i)` | `unsigned long int` | Isotope `i`'s mass number |
| `isotope_mass` | `(unsigned long int: i)` | `short float` | Isotope `i`'s mass in u |
| `isotope_abundance` | `(unsigned long int: i)` | `short float` | Isotope `i`'s natural abundance |
| `isotope_half_life` | `(unsigned long int: i)` | `short float` | Isotope `i`'s half-life in seconds |
| `isotope_is_stable` | `(unsigned long int: i)` | `bool` | Whether isotope `i` is stable |
| `to_string` | `()` | `string` | The element as text |

### `std::chemistry::Formula` (class)

A parsed chemical formula, with groups, hydrates, charges and phases.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Formula(...)` | `()`<br>`(const string&: formula_text)` | — | An empty formula, or one parsed from text such as `"Ca(NO3)2"` |
| `molar_mass` | `()` | `short float` | The molar mass in g/mol |
| `charge` | `()` | `long int` | The charge |
| `atom_count` | `()` | `short float` | How many atoms |
| `element_count` | `()` | `unsigned long int` | How many different elements |
| `count` | `(const string&: symbol)` | `short float` | How many atoms of an element |
| `mass_percent` | `(const string&: symbol)` | `short float` | An element's share of the mass, in percent |
| `electrons` | `()` | `short float` | How many electrons |
| `degree_of_unsaturation` | `()` | `short float` | Rings plus π bonds, from the formula |
| `is_ion` | `()` | `bool` | Whether it has a charge |
| `is_organic` | `()` | `bool` | Whether it's an organic compound |
| `phase` | `()` | `string` | The phase written after it, such as `"aq"` |
| `to_string` | `()` | `string` | The formula as typed |
| `unicode` | `()` | `string` | The formula with subscripts and superscripts |
| `hill` | `()` | `string` | The formula in Hill order |
| `flat` | `()` | `string` | The formula with groups multiplied out |
| `empirical` | `()` | `Formula` | The simplest whole-number ratio |
| `name` | `()` | `string` | The compound's name |
| `moles` | `(short float: grams)` | `short float` | How many moles `grams` grams is |
| `grams` | `(short float: moles)` | `short float` | How many grams `moles` moles is |

### `std::chemistry::Reaction` (class)

A chemical equation that can be balanced and has thermodynamic data.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Reaction(...)` | `()`<br>`(const string&: equation)` | — | An empty reaction, or one parsed from an equation such as `"CH4 + O2 -> CO2 + H2O"` |
| `balance` | `()` | `void` | Balances it in place |
| `is_balanced` | `()` | `bool` | Whether it's balanced |
| `is_reversible` | `()` | `bool` | Whether it's written as reversible |
| `is_redox` | `()` | `bool` | Whether oxidation states change |
| `type` | `()` | `string` | What kind of reaction it is, such as `"combustion"` |
| `reactant_count` | `()` | `unsigned long int` | How many reactants |
| `product_count` | `()` | `unsigned long int` | How many products |
| `reactant_coefficient` | `(unsigned long int: i)` | `short float` | Reactant `i`'s coefficient |
| `product_coefficient` | `(unsigned long int: i)` | `short float` | Product `i`'s coefficient |
| `reactant` | `(unsigned long int: i)` | `string` | Reactant `i`'s formula |
| `product` | `(unsigned long int: i)` | `string` | Product `i`'s formula |
| `has_thermo_data` | `()` | `bool` | Whether thermodynamic data exists for every species |
| `delta_h` | `(short float: temperature)` | `short float` | ΔH in J/mol at a temperature |
| `delta_s` | `(short float: temperature)` | `short float` | ΔS in J/(mol·K) at a temperature |
| `delta_g` | `(short float: temperature)` | `short float` | ΔG in J/mol at a temperature |
| `equilibrium_constant` | `(short float: temperature)` | `short float` | K at a temperature |
| `electrons_transferred` | `()` | `short float` | How many electrons move in a redox reaction |
| `net_ionic` | `()` | `string` | The net ionic equation |
| `complete_ionic` | `()` | `string` | The complete ionic equation |
| `to_string` | `()` | `string` | The equation as text |
| `unicode` | `()` | `string` | The equation with subscripts and arrows |

### `std::chemistry::Prediction` (class)

The details of a predicted reaction: the equation, its kind and why.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Prediction(...)` | `()`<br>`(const string&: reactants)` | — | An empty prediction, or the prediction for the reactants |
| `ok` | `()` | `bool` | Whether the reactants could be read |
| `no_reaction` | `()` | `bool` | Whether nothing happens |
| `equation` | `()` | `string` | The balanced equation |
| `unicode` | `()` | `string` | The equation with subscripts |
| `kind` | `()` | `string` | The kind of reaction, such as `"single replacement"` |
| `explanation` | `()` | `string` | Why these products form |
| `net_ionic` | `()` | `string` | The net ionic equation |
| `complete_ionic` | `()` | `string` | The complete ionic equation |
| `spectators` | `()` | `string` | The spectator ions |
| `notes` | `()` | `string` | Anything else worth knowing |

### `std::chemistry::Molecule` (class)

A graph of atoms and bonds, built atom by atom or from SMILES.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Molecule(...)` | `()` | — | An empty molecule |
| `from_smiles` (static) | `(const string&: smiles)` | `Molecule` | A molecule read from SMILES |
| `add_atom` | `(const string&: symbol)` | `unsigned long int` | Adds an atom and gives its number |
| `add_bond` | `(unsigned long int: a, unsigned long int: b, unsigned long int: order)` | `unsigned long int` | Adds a bond (order 1, 2, 3, or 4 for aromatic) and gives its number |
| `set_formal_charge` | `(unsigned long int: atom, long int: charge)` | `void` | Sets an atom's formal charge |
| `set_position` | `(unsigned long int: atom, short float: x, short float: y, short float: z)` | `void` | Sets an atom's position in pm |
| `add_hydrogens` | `()` | `unsigned long int` | Fills every atom's free valence with hydrogens and gives how many were added |
| `atom_count` | `()` | `unsigned long int` | How many atoms |
| `bond_count` | `()` | `unsigned long int` | How many bonds |
| `atom_symbol` | `(unsigned long int: i)` | `string` | Atom `i`'s element symbol |
| `formal_charge` | `(unsigned long int: i)` | `long int` | Atom `i`'s formal charge |
| `x` | `(unsigned long int: i)` | `short float` | Atom `i`'s x in pm |
| `y` | `(unsigned long int: i)` | `short float` | Atom `i`'s y in pm |
| `z` | `(unsigned long int: i)` | `short float` | Atom `i`'s z in pm |
| `bond_atom_a` | `(unsigned long int: i)` | `unsigned long int` | Bond `i`'s first atom |
| `bond_atom_b` | `(unsigned long int: i)` | `unsigned long int` | Bond `i`'s second atom |
| `bond_order` | `(unsigned long int: i)` | `short float` | Bond `i`'s order |
| `bond_length` | `(unsigned long int: i)` | `short float` | Bond `i`'s length in pm |
| `bond_energy` | `(unsigned long int: i)` | `short float` | Bond `i`'s energy in kJ/mol |
| `lone_pairs` | `(unsigned long int: i)` | `unsigned long int` | Atom `i`'s lone pairs |
| `geometry_at` | `(unsigned long int: i)` | `string` | The VSEPR geometry around atom `i` |
| `hybridization_at` | `(unsigned long int: i)` | `string` | Atom `i`'s hybridization, such as `"sp3"` |
| `charge` | `()` | `long int` | The total charge |
| `formula` | `()` | `string` | The molecular formula |
| `molar_mass` | `()` | `short float` | The molar mass in g/mol |
| `ring_count` | `()` | `unsigned long int` | How many rings |
| `is_valid` | `()` | `bool` | Whether every atom's valence is satisfied |
| `total_bond_energy` | `()` | `short float` | The sum of the bond energies in kJ/mol |
| `estimated_enthalpy_of_formation` | `()` | `short float` | ΔHf estimated from the bond energies, in kJ/mol |
| `fix_lewis_structure` | `(long int: total_charge)` | `void` | Picks the bond orders and formal charges of the textbook Lewis structure |
| `resonance_count` | `(long int: total_charge)` | `unsigned long int` | How many equivalent best Lewis structures there are |
| `layout_2d` | `()` | `void` | Works out 2D coordinates in pm |
| `layout_3d` | `()` | `void` | Works out 3D coordinates in pm from VSEPR electron domains |
| `dipole_moment` | `()` | `short float` | The dipole moment in debye |
| `is_polar` | `()` | `bool` | Whether it's polar |
| `name` | `()` | `string` | The molecule's name, when known |

### `std::chemistry::IonicCrystal` (class)

An ionic solid from a cation and anion, with its structure and lattice energy.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `IonicCrystal(...)` | `()`<br>`(const string&: cation, const string&: anion)` | — | An empty crystal, or one from a cation and an anion, as elements or ions |
| `formula` | `()` | `string` | The formula |
| `name` | `()` | `string` | The name |
| `structure` | `()` | `string` | The crystal structure, such as rock salt |
| `structure_reason` | `()` | `string` | Why that structure was picked |
| `lattice_energy` | `()` | `short float` | The lattice energy in kJ/mol, by Born–Haber when the data exists, then Born–Landé, then Kapustinskii |
| `born_lande` | `()` | `short float` | The lattice energy by the Born–Landé equation |
| `born_mayer` | `()` | `short float` | The lattice energy by the Born–Mayer equation |
| `kapustinskii` | `()` | `short float` | The lattice energy by the Kapustinskii equation |
| `born_haber` | `()` | `short float` | The lattice energy by the Born–Haber cycle |
| `lattice_constant` | `()` | `short float` | The lattice constant in pm |
| `density` | `()` | `short float` | The density in g/cm³ |
| `radius_ratio` | `()` | `short float` | The cation to anion radius ratio |
| `cation_coordination` | `()` | `unsigned long int` | How many anions surround each cation |
| `anion_coordination` | `()` | `unsigned long int` | How many cations surround each anion |
| `percent_ionic` | `()` | `short float` | The percent ionic character |
| `solubility` | `()` | `string` | The solubility from the solubility rules |
| `steps` | `()` | `string` | The Born–Haber cycle's steps as text |

### `std::chemistry::Metal` (class)

A pure metal or an alloy given by atom fractions, such as `"Cu:0.7, Zn:0.3"`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Metal(...)` | `()`<br>`(const string&: composition)` | — | An empty metal, or a metal or alloy such as `"Cu:0.7, Zn:0.3"` |
| `name` | `()` | `string` | The common name, such as brass or bronze |
| `formula` | `()` | `string` | The composition |
| `structure` | `()` | `string` | The crystal structure |
| `type` | `()` | `string` | The kind of alloy, such as a substitutional solid solution |
| `lattice_constant` | `()` | `short float` | The lattice constant in pm, by Vegard's law |
| `density` | `()` | `short float` | The density in g/cm³ |
| `packing_fraction` | `()` | `short float` | The fraction of space the atoms fill |
| `coordination` | `()` | `unsigned long int` | How many neighbours each atom has |
| `fermi_energy` | `()` | `short float` | The Fermi energy in eV, from the free-electron model |
| `melting_point` | `()` | `short float` | The melting point in K |
| `valence_electrons_per_atom` | `()` | `short float` | The average valence electrons per atom |
| `notes` | `()` | `string` | Which values were estimated |

### `std::chemistry::PhaseDiagram` (class)

The phase diagram of a substance.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `PhaseDiagram(...)` | `()`<br>`(const string&: substance)` | — | An empty diagram, or one for a substance by name or formula |
| `ok` | `()` | `bool` | Whether the substance was found or estimated |
| `name` | `()` | `string` | The substance's name |
| `phase_at` | `(short float: temperature, short float: pressure)` | `string` | The phase at a temperature and pressure |
| `describe` | `(short float: temperature, short float: pressure)` | `string` | A sentence about the phase at that point |
| `vapor_pressure` | `(short float: temperature)` | `short float` | The vapor pressure at a temperature |
| `sublimation_pressure` | `(short float: temperature)` | `short float` | The sublimation pressure at a temperature |
| `melting_pressure` | `(short float: temperature)` | `short float` | The pressure on the melting curve at a temperature |
| `boiling_temperature` | `(short float: pressure)` | `short float` | The boiling point at a pressure |
| `melting_temperature` | `(short float: pressure)` | `short float` | The melting point at a pressure |
| `triple_temperature` | `()` | `short float` | The triple point's temperature |
| `triple_pressure` | `()` | `short float` | The triple point's pressure |
| `critical_temperature` | `()` | `short float` | The critical temperature |
| `critical_pressure` | `()` | `short float` | The critical pressure |
| `notes` | `()` | `string` | Which values were estimated |

### `std::chemistry::Gas` (class)

An equation of state for a gas, such as van der Waals or Peng–Robinson.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Gas(...)` | `()`<br>`(const string&: model, const string&: substance)` | — | An ideal gas, or the named equation of state for a substance |
| `name` | `()` | `string` | The model's name |
| `pressure` | `(short float: temperature, short float: molar_volume)` | `short float` | The pressure at a temperature and molar volume |
| `molar_volume` | `(short float: temperature, short float: pressure)` | `short float` | The molar volume at a temperature and pressure |
| `compressibility` | `(short float: temperature, short float: pressure)` | `short float` | The compressibility factor Z = PV/RT |
| `fugacity_coefficient` | `(short float: temperature, short float: pressure)` | `short float` | The fugacity coefficient |
| `saturation_pressure` | `(short float: temperature)` | `short float` | The vapor pressure at a temperature |
| `phase` | `(short float: temperature, short float: pressure)` | `string` | The phase the model gives at a temperature and pressure |
