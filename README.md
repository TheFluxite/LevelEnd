# Level End

Many levels keep going after the gameplay is over, for example with credits.
With this mod you set where a level really ends (e.g. 90%), and your progress is
shown towards that point, next to the real percent: `63% (70%)`, `90% (100%)`.

- Set the end with the **End** button in the pause menu ("Use 90.12%" takes your
  current position) or on the level page.
- Shown on the progress bar, in the pause menu, on the level page, in the level
  lists and on "New Best". Bests from before you set the end are converted too.
- Works with Mega Hack's accurate percent and its status labels (`{percent}` and
  `{best_run}`; noclip accuracy is left alone).
- The mod settings (gear in the End menu) choose between `63% (70%)`, `70% (63%)`, `70%` and `63%`.
- Not available for main levels and platformers.

## Leaderboards

The mod only changes what is drawn. It never writes to the level or changes the
percent the game calculates, so saves, leaderboards and everything sent to the
servers keep the real percent.

## Building

`geode build -p windows`, tests: `test/run.sh`
