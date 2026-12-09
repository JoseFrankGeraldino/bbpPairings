BBP Pairings, a Swiss-system chess tournament engine
created by Bierema Boyz Programming
See LICENSE.txt for copyright and licensing information.

The most recent official version of this program can be downloaded at
<https://github.com/BieremaBoyzProgramming/bbpPairings/releases>.
The version at <https://github.com/BieremaBoyzProgramming/bbpPairings> may
include changes that have not yet been included in a release.


BBP Pairings is an engine for pairing players in a Swiss-system chess
tournament. It attempts to implement rules specified in the FIDE handbook. It is
not a full tournament manager, just an engine for computing the pairings.

The program currently implements the 2025 rules for the Dutch system (the
effective date for the rules was delayed to 2026). It also includes an
implementation of the Burstein system as specified from 1 February 2026
(C.04.4.2, approved on 28 October 2025), article by article; see "Burstein
system" below. The implementation of the Burstein system has not been endorsed
by FIDE.

The program's interface is designed to be very similar to that described in the
advanced user manual for JaVaFo 1.4 (with permission to do so from the author,
Roberto Ricca). The remainder of this document lists the points of divergence.
For more informaton about JaVaFo, please visit <www.rrweb.org/javafo>. This
documentation assumes full understanding of the JaVaFo AUM.

Hereafter, we will use the name "JaVaFo" to refer to JaVaFo 1.4.

Tournament files
-------
BBP Pairings is designed to support the TRF-2026 file format, as specified by
FIDE's Technical Commission. Certain features like free points and adjustable
point values for adjourned games are not currently supported.

Backwards compatability is provided for the previous file format, TRF(bx), an
extension of the TRF(x) format defined for JaVaFo. The rest of this section
provides more info on how TRF(bx) extends TRF(x) and inferences performed while
reading tournament files.

The first extension may be viewed by some as a deviation from TRF(x). In JaVaFo,
if no acceleration values are specified using XXA codes in the TRF(x), then the
default is that there is no acceleration. BBP Pairings matches this behavior
for both the Dutch and the Burstein system: the 2026 rules of the Burstein
system pair their first rounds, the seeding rounds (half the rounds of the
tournament, rounded down, but at most 4), with the Dutch system instead of
defining an acceleration.

JaVaFo attempts to infer the point system used for the tournament (the number of
points for wins and for draws) from the players' scores listed in the TRF. This
is easy to do if not all players have exactly the same ratio of wins to draws,
and it is very difficult to construct a tournament paired using the Dutch rules
in which knowing the players' current scores is insufficient to compute the
correct pairings (though contrived examples do exist).

The Burstein system differs in that the point system plays an integral part in
ranking the players. The Index (Buchholz, then Sonneborn-Berger) is computed
from the registered points, a round that a player did not play counts as a round
played against himself, and each zero-point bye of the series of zero-point
byes that reaches the current round counts as a draw for the player's
opponents. The program therefore needs to know the number of points given for
draws and for zero-point byes and cannot infer them.

For this reason, we must introduce another extension to the TRF(bx) format. The
extension uses codes BBW, BBD, BBL, BBZ, BBF, and BBU for specifying the number
of points awarded for a win, draw, played loss, zero-point bye, forfeit loss, or
pairing-allocated bye, respectively. The format is
BBW pp.p
BBD pp.p
...
Thus, for a tournament with 3 points for wins and 1 point for draws, the TRF(bx)
should contain the lines
BBW  3.0
BBD  1.0
If BBU is not specified, it defaults to the score for a win. All other
parameters default individually to particular values (1.0, 0.5, or 0.0) if not
specified.

If the tournament uses the standard point system, these lines are not necessary.

Because this requirement causes an incompatibility with the TRF(x)
representation of non-standard point system tournaments that could be overlooked
when exchanging files, BBP Pairings checks that all players' scores are computed
correctly from the tournament results. If this is not the case, it issues an
error message and refuses to proceed.



BBP Pairings does not support random selection of the initial piece color. The
initial piece color must be specified when generating the pairings for the first
round of the tournament (or more precisely, any round of the tournament in which
no player has previously been assigned a color).

Let Round F refer to the first round where a color assignment is listed in the
TRF(xb) for a certain tournament. If the initial piece color of the tournament
is not specified, it is assumed to be the Round-F color of the highest player
who participated in the pairing of Round F or an earlier round (where "highest
player" is defined by pairing IDs or positional IDs, depending on whether the
"rank" configuration option is used). If this highest player does not have a
color listed for Round F, we use the Round-F color of the second highest player
who participated in the pairing of Round F or earlier, but reverse the color,
and so on.

Note that if pairing numbers are reordered after pairing the first round, the
inferred initial color might not be correct, and the correct initial color
should be specified for every round.


BBP Pairings outputs files using the codes introduced in the 2026 version of the
TRF, but it can also read files produced using the codes specified in the JaVaFo
AUM.


Random Tournament Generator
---------------------------
The point value parameters not supported in JaVaFo 1.4 can be set using the keys
PointsForLoss, PointsForForfeitLoss (applies to zero-point byes as well), and
PointsForPAB. All of these have default values of 0.0, except the last, which by
default is set equal to PointsForWin.

Two more keys describe what the generated file declares:

  Acceleration=Baku   Pair the tournament with the Baku acceleration method
                      (C.04.7) and write record 192 (FIDE_DUTCH_2026_BAKU, or
                      FIDE_BURSTEIN_BAKU with the Burstein system). The point
                      system must give a win twice the value of a draw and a
                      loss no points, else the program stops with exit code 3.
  Acceleration=None   No acceleration (the default).
  TieBreaks=PTS BH SB Write the descriptors as record 202. The engine does not
                      compute tie-breaks: a checker of the standings does. Up to
                      120 characters: letters, digits and / : . _ - , and spaces.
                      The ranks written in the file stay those of points and
                      pairing number: a check of the standings against the
                      declared tie-breaks reports the players whose rank they
                      change.

Game results follow a rating model: the expected score of the stronger player is
the normal distribution function of (rating difference * 7 / 2000), a standard
deviation of about 286 points, which gives 0.64 at 100, 0.76 at 200, 0.85 at 300
and 0.92 at 400 points, as close to the FIDE rating table as the table itself
is to a normal curve. The generator does not read the table. DrawPercentage
caps the probability of a draw, ForfeitRate the probability of forfeits.

BBP Pairings allows the user to specify a random seed on the command line when
generating a random tournament. This can simplify data exchange when testing
and helps simplify reproducibility for bug reports.

The first line of the output file includes the seed used to generate the
tournament. The line is written before the tournament is generated in case the
program fails to generate the tournament for whatever reason, such as a program
crash.

Burstein system
---------------
The Burstein system follows the text applying from 1 February 2026
(C.04.4.2). Where each article is implemented (src/swisssystems/burstein.cpp)
and tested (test/tests):

- 1.6 Seeding rounds: min(rounds / 2, 4) rounds paired with the Dutch system
  (computeMatching; burstein_2026_seeding).
- 1.7, 1.8 Index: Buchholz, then Sonneborn-Berger, then pairing number; a round
  not played counts as played against himself, zero-point byes up to the
  current round count as draws for the opponents, acceleration points are
  excluded (getOpponentScore, calculateIndexSums, MetricScores;
  burstein_2026_index).
- 2.1 [C1] to [C3] and 2.2 [C4]: compatible; every edge of the matching is a
  compatible pair and the matching pairs all players still to be paired, so
  every bracket leaves a complete pairing for the players below
  (pairBracket; burstein_2026_c5, burstein_2026_c7).
- 3.1 Pairing-allocated bye: eligible ([C2]), leaves a complete pairing, lowest
  score, most games played, lowest rank (computeMatching, canPairAllExcept;
  burstein_2026_bye, burstein_bye_checklist).
- 1.9.2, 3.2 Brackets: the incoming floaters and the highest scoregroup not
  paired yet, paired from the top scoregroup down (pairBracket).
- 2.3.1 [C5] maximise the pairs of the bracket, 2.3.2 [C6] minimise the scores
  of the outgoing floaters in descending order, 2.3.3 [C7] the next bracket
  (outgoing floaters and next scoregroup) complies best with [C5] and [C6],
  2.3.4 [C8] minimise the players without their colour preference: one field
  each in the edge weight, in this order of priority, the score criteria with
  one field per score level (computeEdgeWeight, insertFloaterScoreFields;
  burstein_2026_c5, burstein_2026_c6, burstein_2026_c7, burstein_2026_c8).
- 3.2.2, 4 Order of pairings: among the best pairings, the first one by BSN
  (Index order in the bracket), the opponent of BSN 1 with the largest BSN
  first, a floater (BSN 0) last, then BSN 2, and so on (pairBracket;
  burstein_2026_order).
- 5 Colours, with C.04.2 3.4 (only played games count in the colour history)
  (choosePlayerColor; every test above states the colour rule it shows).

[C7] is read as: among the choices of outgoing floaters equal on [C5] and
[C6], prefer the one whose next bracket has more pairs, then outgoing floaters
with lower scores.

Checklist
---------
The checklist format of BBP Pairings is similar to that used by JaVaFo. However,
since the Burstein system does not take into account previous floaters, those
columns have been removed. In their place are new columns for the Buchholz and
the Sonneborn-Berger values, the two parts of the Index that ranks the players
(then the pairing number). Rounds that the player did not play are counted as
described in the Burstein rules (C.04.4.2, 1.7.2).

For the Dutch system, the column C2 indicates whether a given player is eligible
for the pairing-allocated bye (Y if yes, N if no). The C14 and C16 columns
indicate the floating direction of the player on the previous and
next-to-previous rounds, respectively (U for upfloat, D for downfloat).

BBP Pairings has the additional option to generate checklist files while
generating or checking tournaments, not just when pairing individual rounds. In
this case, the tables for all of the rounds are put into the same file, with
round number indications appearing between them.

Command line arguments
----------------------
BBP Pairings always performs pairings using a weighted matching algorithm, so it
does not use the -w and -q options of JaVaFo.

Since BBP Pairings supports more than one Swiss system, an argument specifying
which Swiss system to use for pairing is required.

The acceptable syntax forms for running BBP Pairings are:
bbpPairings.exe [-r]
bbpPairings.exe [-r] (--burstein | --dutch) input-file -c [-l [check-list-file]]
bbpPairings.exe [-r] (--burstein | --dutch) input-file -p [output-file] [-l [check-list-file]]
bbpPairings.exe [-r] (--burstein | --dutch) (model-file -g | -g [config-file]) -o trf_file [-s random_seed] [-l [check-list-file]]

If bbpPairings.exe is not in the search path, the path to the executable should
be substituted for bbpPairings.exe. For example, on Unix-based systems, if
bbpPairings.exe is in the current directory, you could replace bbpPairings.exe
with ./bbpPairings.exe

Error codes
-----------
When the program encounters an error, it usually prints a message describing the
error to the standard error stream. (As an exception, an error while generating
a checklist file may be written to the checklist file itself and not reported
elsewhere.) If the program does not complete its main operation because of an
error, the program also returns error codes that a calling program can use to
categorize the cause of the error. The following codes are used in the following
situations:
0: The program completed successfully.
1: The operation could not be completed because no valid pairing exists for the
   current round of the tournament. When checking a tournament (-c), 1 means
   instead that the check found at least one round whose pairings differ from
   the checker's (see "Checker report"); a round where the checker finds no
   valid pairing counts as a difference.
2: The program encountered an unexpected error.
3: Some part of the request was invalid, for example, a wrongly formatted input
   file.
4: The request may be valid, but the size of the data could not be handled by
   the program, either because it ran out of memory or due to size constraints
   specified at compile time or imposed by the compiler. (This error code is not
   triggered during checklist generation.)
5: There was an error while attempting to access a file; for example, the input
   file might not exist or might not be readable. (This error code is not
   triggered for checklist files.)

Checker report
--------------
With -c, the checker prints one block per round: the line "<file>: Round #n",
then a line "  Result: consistent" or "  Result: INCONSISTENT. First difference:
checker W - B, tournament W - B" (pairing numbers, 0 for a bye) naming the
first row of the table of differences that follows it, and a final line
"<file>: CONSISTENT|INCONSISTENT, k of n rounds match the checker.". The exit
code is 0 when every round is consistent, 1 when at least one is not, 3 when
the file is invalid or has no player, and 5 when it cannot be read.

Time complexity
---------------
Let n denote the largest player ID in a given tournament and r the number of
rounds already played. For simplicity, assume r is O(n).

Pairing a single round using the Burstein system is believed to take time
O(s * n^3), where s is the number of occupied score groups: each bracket
computes a maximum weight matching of the players still to be paired, then
updates it once per player of the bracket.

For the Dutch system, pairing a round is believed to take time
O(n^3 * s^2 * log n), where s is the number of occupied score groups
in the current round. Note that if the point system (the number of points for
wins and for draws) is treated as constant and there is no acceleration, then s
is O(r), since the point values are rational numbers, and in that case, the
runtime is O(n^3 * r^2 * log n). If we also assume that r is O(log n), then the
runtime is O(n^3 * (log n)^3).

The core of the pairing engine is an application of the simpler of the two
weighted matching algorithms exposited in "An O(EV log V) Algorithm for Finding
a Maximal Weighted Matching in General Graphs," by Zvi Galil, Silvio Micali, and
Harold Gabow, 1986.
