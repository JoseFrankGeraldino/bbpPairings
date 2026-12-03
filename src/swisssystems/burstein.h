#ifndef BURSTEIN_H
#define BURSTEIN_H

#include <list>
#include <ostream>
#include <utility>

#include <matching/computer.h>
#include <tournament/tournament.h>
#include <utility/dynamicuint.h>

#include "common.h"

#ifndef OMIT_BURSTEIN
namespace swisssystems
{
  namespace burstein
  {
    /**
     * The edge weights hold one field per quality criterion and one field per
     * score level for the criteria on the scores of the floaters
     * (C.04.4.2 2.3), so their size depends on the tournament. This is the
     * edge weight type of the Dutch system too (see
     * matching/templateinstantiation.h).
     */
    typedef
      matching::Computer<utility::uinttypes::DynamicUint>
      matching_computer;

    std::list<Pairing> computeMatching(
      tournament::Tournament &&,
      std::ostream *const = nullptr);

    struct BursteinInfo final : public Info
    {
      std::list<Pairing> computeMatching(
        tournament::Tournament &&tournament,
        std::ostream *const ostream
      ) const override
      {
        return burstein::computeMatching(std::move(tournament), ostream);
      }
    };
  }
}
#endif

#endif
