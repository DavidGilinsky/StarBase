// ---------------------------------------------------------------------------
// Author:        David Gilinsky
// File:          tests/canon_test.cpp
// Purpose:       Tests for offline target-name canonicalization: catalog
//                spacing, separators, idempotence, placeholders, and leaving
//                unrecognized names untouched. Pure; no database.
// Created:       2026-07-25
// Last Modified: 2026-07-25
// Version:       0.1.0
// License:       GPL-3.0-or-later
// ---------------------------------------------------------------------------
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

#include "canon.hpp"

namespace {
namespace n = starbase::names;
int g_failures = 0;
void eq(const std::string& raw, const std::string& want) {
    const auto c = n::canonicalize(raw);
    if (c.canonical != want) {
        std::cerr << "FAIL: '" << raw << "' -> '" << c.canonical << "', want '" << want << "'\n";
        ++g_failures;
    }
}
void check(bool ok, const std::string& what) {
    if (!ok) { std::cerr << "FAIL: " << what << "\n"; ++g_failures; }
}
}  // namespace

int main() {
    // ---- catalog spacing and separators ----
    eq("M31", "M 31");
    eq("M 31", "M 31");            // idempotent
    eq("M101", "M 101");
    eq("m 13", "M 13");           // case-folded acronym
    eq("Messier 42", "M 42");
    eq("NGC7000", "NGC 7000");
    eq("NGC_7000", "NGC 7000");
    eq("ngc-7000", "NGC 7000");
    eq("NGC 7000", "NGC 7000");
    eq("ic434", "IC 434");
    eq("IC 434", "IC 434");
    eq("Sh2-199", "Sh2-199");     // idempotent, dash separator
    eq("sh2 199", "Sh2-199");
    eq("Sharpless 199", "Sh2-199");
    eq("Abell 2634", "Abell 2634");
    eq("aco2634", "Abell 2634");
    eq("b33", "B 33");            // Barnard
    eq("barnard 33", "B 33");
    eq("ngc7000a", "NGC 7000A");  // trailing component letter, uppercased

    // ---- minor planets, in the Minor Planet Center's formal form ----
    eq("(433) Eros", "(433)");
    eq("(433)", "(433)");
    eq("( 00433 )  Eros", "(433)");
    eq("(9202)", "(9202)");
    eq("(1036) Ganymed", "(1036)");
    eq("2024 AB1", "2024 AB1");
    eq("1999  XS35", "1999 XS35");
    eq("2003 UB", "2003 UB");
    {
        auto c = n::canonicalize("(433) Eros");
        check(c.catalog == "MPC" && c.changed && !c.placeholder, "a numbered minor planet's catalog is MPC");
        check(n::canonicalize("2024 AB1").catalog == "MPC", "a provisional designation's catalog is MPC");
        check(n::designations("(433) Eros") == std::vector<std::string>{"(433)"}, "a minor planet has 1 designation");
        // Not the formal form: left as written, with no catalog.
        for (const char* other : {"433", "433 Eros", "(0)", "(abc)", "(433)Eros", "2024 ab1", "2024 A1",
                                  "2024AB1", "1234 ABCD", "C/2023 A3", "(12345678)", "2024 AB12345"}) {
            auto o = n::canonicalize(other);
            check(o.catalog != "MPC", std::string("not a minor planet: ") + other);
        }
        // The catalogs are untouched by it.
        check(n::canonicalize("M 31").catalog == "M" && n::canonicalize("IC 342").catalog == "IC", "catalogs unchanged");
    }

    // ---- catalog reported, changed flag ----
    {
        auto c = n::canonicalize("m31");
        check(c.catalog == "M", "catalog acronym reported");
        check(c.changed, "M31 is a change");
    }
    check(!n::canonicalize("M 31").changed, "already-canonical is not a change");

    // ---- names we must NOT mangle ----
    eq("Icarus", "Icarus");           // 'ic' must not swallow a word
    eq("Barnard's Galaxy", "Barnard's Galaxy");
    eq("North America Nebula", "North America Nebula");
    eq("SAC Abell 2634", "SAC Abell 2634");  // prefix not at the start
    eq("vdB 142", "vdB 142");
    eq("  NGC   6960 ", "NGC 6960");   // trimmed and collapsed

    // ---- Messier <-> NGC/IC equivalence collapses to the Messier form ----
    eq("NGC224", "M 31");
    eq("ngc 224", "M 31");
    eq("NGC 5457", "M 101");
    eq("IC4725", "M 25");            // an IC-numbered Messier
    eq("NGC 7000", "NGC 7000");     // no Messier equivalent: unchanged
    eq("M 45", "M 45");             // Pleiades: no NGC/IC, stays Messier

    // ---- designations(): every equivalent form, from either input spelling ----
    {
        auto has = [](const std::vector<std::string>& v, const std::string& s) {
            return std::find(v.begin(), v.end(), s) != v.end();
        };
        auto d1 = n::designations("M31");
        check(d1.size() == 2 && has(d1, "M 31") && has(d1, "NGC 224"), "M31 -> {M 31, NGC 224}");
        auto d2 = n::designations("ngc 224");
        check(d2.size() == 2 && has(d2, "M 31") && has(d2, "NGC 224"), "NGC 224 -> {M 31, NGC 224}");
        auto d3 = n::designations("M45");
        check(d3.size() == 1 && has(d3, "M 45"), "M45 -> {M 45} (no equivalent)");
        auto d4 = n::designations("NGC 7000");
        check(d4.size() == 1 && has(d4, "NGC 7000"), "NGC 7000 -> {NGC 7000}");
    }

    // ---- placeholders ----
    check(n::canonicalize("Target").placeholder, "'Target' is a placeholder");
    check(n::canonicalize("FlatWizard").placeholder, "'FlatWizard' is a placeholder");
    check(n::canonicalize("").placeholder, "empty is a placeholder");
    check(!n::canonicalize("M 31").placeholder, "a real object is not a placeholder");

    if (g_failures == 0) { std::cout << "canon_test: all checks passed\n"; return 0; }
    std::cerr << "canon_test: " << g_failures << " check(s) failed\n";
    return 1;
}
