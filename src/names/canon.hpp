// ---------------------------------------------------------------------------
// Author:        David Gilinsky
// File:          src/names/canon.hpp
// Purpose:       Offline canonicalization of astronomical target names to the
//                CDS/IAU written form (M31 -> "M 31", NGC_7000 -> "NGC 7000").
//                FITS itself prescribes no OBJECT-name syntax; this normalizes
//                the common catalog designations and flags non-object
//                placeholders. Pure: no database, no network.
// Created:       2026-07-25
// Last Modified: 2026-12-18
// Version:       0.2.0
// License:       GPL-3.0-or-later
// ---------------------------------------------------------------------------
#pragma once

#include <string>
#include <vector>

namespace starbase::names {

struct Canon {
    std::string canonical;    // normalized name (input trimmed if no rule applied)
    std::string catalog;      // matched acronym (e.g. "NGC", "M"), empty if none
    bool placeholder = false; // a non-object placeholder (Target, FlatWizard, ...)
    bool changed = false;     // canonical differs from the raw input
};

// Canonicalize a raw OBJECT value. Recognizes the common catalogs (M, NGC, IC,
// UGC, PGC, Arp, Abell, Sh2, LBN, LDN, Cr, Mel, vdB, Ced, B, Caldwell), inserts
// the standard acronym/number spacing, and leaves anything it does not
// recognize unchanged (never a hard failure). Placeholder values resolve with
// placeholder=true and the name unchanged. A minor planet in the Minor Planet
// Center's formal form resolves with catalog "MPC": "(433) Eros" and "(433)"
// both to "(433)", and "2024 AB1" to itself. Its place on the sky changes, so
// callers must not send one to a name service for coordinates.
Canon canonicalize(const std::string& raw);

// All equivalent canonical designations for a raw name, in the CDS written form.
// Cross-references the Messier catalog to its NGC/IC equivalents, so "M31",
// "M 31", "NGC224", and "NGC 224" all yield {"M 31", "NGC 224"} and a search on
// any of them finds the object. Always returns at least the canonical form; a
// name with no cross-reference (or a non-catalog name) returns just that one.
std::vector<std::string> designations(const std::string& raw);

}  // namespace starbase::names
