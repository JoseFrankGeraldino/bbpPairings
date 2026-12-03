#ifndef MATCHINGTEMPLATEINSTANTIATION_H
#define MATCHINGTEMPLATEINSTANTIATION_H

#include <swisssystems/burstein.h>
#include <swisssystems/dutch.h>

// The Burstein system uses the edge weight type of the Dutch system, which must
// be instantiated only once.
#if defined(OMIT_BURSTEIN) || !defined(OMIT_DUTCH)
#define MATCHING_EDGE_WEIGHT_BURSTEIN(a)
#else
#define MATCHING_EDGE_WEIGHT_BURSTEIN(a) \
a(swisssystems::burstein::matching_computer::edge_weight)
#endif

#ifdef OMIT_DUTCH
#define MATCHING_EDGE_WEIGHTS_DUTCH(a)
#else
#define MATCHING_EDGE_WEIGHTS_DUTCH(a) \
a(swisssystems::dutch::matching_computer::edge_weight)
#endif

// This macro is called in the cpp files of the matching code to instantiate the
// templates needed for the Swiss systems.

#define INSTANTIATE_MATCHING_EDGE_WEIGHT_TEMPLATES(a) \
MATCHING_EDGE_WEIGHT_BURSTEIN(a) MATCHING_EDGE_WEIGHTS_DUTCH(a)

#endif
