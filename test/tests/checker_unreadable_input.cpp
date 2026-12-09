// A check that cannot read its input must not look like a clean or a failed
// check: a missing file exits with 5 and a file without players with 3.
#include <fstream>

void TEST_FUNCTION(const testing::Context &context)
{
  const auto exe = context.exe_path.string();
  const auto no_players =
    (context.data_folder_path / STRINGIFY(TEST_ID) ".noplayers").string();
  {
    std::ofstream file(no_players);
    file << "012 No players\r\n";
  }
  testing::run(
    exe
    + " --dutch "
    + (context.data_folder_path / STRINGIFY(TEST_ID) ".missing").string()
    + " -c > /dev/null 2>&1; [ $? -eq 5 ]");
  testing::run(
    exe
    + " --dutch "
    + no_players
    + " -c > /dev/null 2>&1; [ $? -eq 3 ]");
}
