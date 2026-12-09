// The generator configuration refuses an acceleration it does not know, an
// empty tie-break list, tie-breaks with characters descriptors do not use, one
// that is too long, and Baku acceleration with a point system it does not
// apply to (C.04.7 Article 1.1): all exit with 3, the invalid-request code.
#include <fstream>

void TEST_FUNCTION(const testing::Context &context)
{
  const auto exe = context.exe_path.string();
  const auto config =
    (context.data_folder_path / STRINGIFY(TEST_ID) ".config.output").string();
  const auto output =
    (context.data_folder_path / STRINGIFY(TEST_ID) ".output").string();
  const char *const lines[] = {
    "Acceleration=Swiss",
    "TieBreaks= ",
    "TieBreaks=BH;SB",
    "TieBreaks=PTS PTS PTS PTS PTS PTS PTS PTS PTS PTS PTS PTS PTS PTS PTS "
      "PTS PTS PTS PTS PTS PTS PTS PTS PTS PTS PTS PTS PTS PTS PTS PTS",
    "Acceleration=Baku\r\nPointsForDraw=0.3" };
  for (const char *const line : lines)
  {
    {
      std::ofstream file(config, std::ios::binary);
      file << "PlayersNumber=8\r\n" << line << "\r\n";
    }
    testing::run(
      exe
      + " --dutch -g "
      + config
      + " -o "
      + output
      + " -s 1 > /dev/null 2>&1; [ $? -eq 3 ]");
  }
}
