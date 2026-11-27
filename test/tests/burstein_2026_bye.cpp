// C.04.4.2 3.1 (version applying from 1 February 2026): the pairing-allocated
// bye goes to the eligible player with the lowest score, then the most played
// games, then the lowest rank. Players 4 and 5 have 0 points; player 5 has the
// lower Index (a zero-point bye counts as a draw for the opponents, and as a
// round against himself for the player) but played one game less, so player 4
// receives the bye.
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
