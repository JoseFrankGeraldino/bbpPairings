// C.04.4.2 (version applying from 1 February 2026): after the seeding rounds the
// players of a bracket are ranked by the Index (Buchholz, then Sonneborn-Berger,
// then pairing number) and the highest ranked player is paired with the lowest
// ranked compatible opponent. In the 1.5 point scoregroup the Buchholz values
// are 2.5 (player 5), 1.5 (player 1) and 0.5 (player 6): player 5 meets player
// 6 (player 1 was already met), and player 1 floats down to player 2.
void TEST_FUNCTION(const testing::Context &context)
{
  auto output_filename = STRINGIFY(TEST_ID) ".output";
  testing::run(
    context.exe_path.string()
    + " --burstein "
    + (context.data_folder_path / STRINGIFY(TEST_ID) ".input").string()
    + " -p "
    + (context.data_folder_path / output_filename).string());
  testing::assert_file_content_matches(
    context.data_folder_path / output_filename,
    context.data_folder_path / STRINGIFY(TEST_ID) ".output.expected");
}
