#pragma once
namespace ffx {
void installMovieDialogue(bool captionsOnly=false);
void resetMovieDialogue();
bool movieDialogueVoiced();
bool nativeMoviePlaying();
bool movieDialogueVoicedAt(unsigned epoch);
}
