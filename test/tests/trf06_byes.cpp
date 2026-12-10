// A TRF06 file (2006 format, no tags after 132, results 1 = 0 + - only) writes
// a bye as the opponent 0000 with the result of a game. 1 is read as the
// pairing-allocated bye and 0 as a zero-point bye, so the checker reproduces
// every round of a tournament with byes, forfeits and a retirement.
void TEST_FUNCTION(const testing::Context &context)
{
  auto output_filename = STRINGIFY(TEST_ID) ".output";
  testing::run(
    context.exe_path.string()
    + " --dutch "
    + (context.data_folder_path / STRINGIFY(TEST_ID) ".input").string()
    + " -c > "
    + (context.data_folder_path / output_filename).string());
  testing::assert_file_content_matches(
    context.data_folder_path / output_filename,
    context.data_folder_path / STRINGIFY(TEST_ID) ".output.expected");
}
