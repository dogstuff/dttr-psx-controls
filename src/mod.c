#include <dttr_sdk.h>

DTTR_MODS_INFO("ps1-controls", PSX_CONTROLS_VERSION, "Lentil")

static const DTTR_Mods_Context *mod_ctx;
static DTTR_Core_PatchGroup *patches;
static DTTR_PCDOGS_F_Camera_CalculateFollowAngles_proto original_calc_follow_angles;
static DTTR_PCDOGS_F_Trail_SpawnFromEntry_proto original_spawn_from_entry;
static const int32_t *transition_paused;
static DTTR_PCDOGS_T_Input_State *input_current_p1;

static bool __cdecl calc_follow_angles_detour(
	DTTR_PCDOGS_T_Camera_Runtime *camera,
	DTTR_PCDOGS_T_Actor_State *actor,
	DTTR_PCDOGS_T_Camera_Pose *pose,
	DTTR_PCDOGS_T_PKG_CameraDef *cam_def
) {
	// The game returns false during a transition pause and leaves the pose untouched.
	if (*transition_paused) {
		return false;
	}

	const DTTR_PCDOGS_T_Player_ControllerRecordView *record =
		(const DTTR_PCDOGS_T_Player_ControllerRecordView *)actor->record_ptr;

	// The PS1 roll camera needs both a positive timer and a nonzero transition speed.
	if (!cam_def->transition_speed || !record || (int8_t)record->attachment_ticks <= 0) {
		return original_calc_follow_angles(camera, actor, pose, cam_def);
	}

	// PS1 keeps these flags cleared after entering its roll-camera branch.
	cam_def->flags &= ~(DTTR_PCDOGS_CAMERA_DEFINITION_AVOID_POSITIVE_YAW
		| DTTR_PCDOGS_CAMERA_DEFINITION_AVOID_NEGATIVE_YAW);

	// Start the follow calculation behind the puppy, wrapping its blended facing to one turn.
	pose->angle_horizontal = (actor->facing_current + actor->facing_blend)
		& DTTR_PCDOGS_MATH_ANGLE_WRAP_MASK;

	// Ignore camera rotation buttons.
	uint32_t saved_buttons = input_current_p1->button_bits;
	input_current_p1->button_bits &= ~(DTTR_PCDOGS_INPUT_BUTTON_LEFT_TRIGGER
		| DTTR_PCDOGS_INPUT_BUTTON_RIGHT_TRIGGER
		| DTTR_PCDOGS_INPUT_BUTTON_CAMERA_YAW_NEGATIVE
		| DTTR_PCDOGS_INPUT_BUTTON_CAMERA_YAW_POSITIVE);

	// Let the game handle pitch and collisions with manual orbit suppressed.
	bool result = original_calc_follow_angles(camera, actor, pose, cam_def);

	// Other input handlers share this snapshot and need the original buttons.
	input_current_p1->button_bits = saved_buttons;

	return result;
}

static DTTR_PCDOGS_T_Actor_State *__cdecl spawn_from_entry_detour(
	DTTR_PCDOGS_T_Actor_State *actor, int32_t trail_index
) {
	DTTR_PCDOGS_T_Actor_State *trail = original_spawn_from_entry(actor, trail_index);

	// Undo the PC-only trail-height addition at the end of Trail_SpawnFromEntry..
	if (trail && trail_index >= 1 && trail_index <= 4) {
		trail->position.y = (uint32_t)trail->position.y - DTTR_PCDOGS_MATH_Q12_ONE;
	}

	return trail;
}

DTTR_MODS_INIT {
	mod_ctx = ctx;

	// Resolve the game's live pause flag and input state before the camera hook can run.
	transition_paused = DTTR_PCDOGS_D_Camera_InterpolateTransition_Paused->Ptr();

	DTTR_PCDOGS_T_Input_State (*inputs)[DTTR_PCDOGS_INPUT_PLAYER_COUNT] =
		DTTR_PCDOGS_D_Camera_CalculateFollowAngles_InputStateCurrentP1->Ptr();

	if (!transition_paused || !inputs) {
		DTTR_MODS_LOG_ERROR(ctx, "ps1-controls: missing %s",
			!transition_paused ? "camera transition pause flag" : "P1 input state");
		return false;
	}

	input_current_p1 = *inputs; // [0]

	DTTR_PCDOGS_T_Patch_Report report = {0};

	const DTTR_PCDOGS_T_Patch_Spec specs[] = {
		DTTR_PCDOGS_F_Camera_CalculateFollowAngles->PatchSpec(
			true, calc_follow_angles_detour, &original_calc_follow_angles
		),
		DTTR_PCDOGS_F_Trail_SpawnFromEntry->PatchSpec(
			true, spawn_from_entry_detour, &original_spawn_from_entry
		),
	};

	DTTR_Result result = DTTR_PCDOGS_INSTALL_PATCHES(
		&ctx->runtime, specs, &patches, &report
	);
	if (!DTTR_ResultOK(result)) {
		DTTR_MODS_LOG_ERROR(
			ctx, "ps1-controls: patch %zu failed: %s (%s)",
			report.failed_index, DTTR_StatusName(result.status),
			result.message ? result.message : "no detail"
		);
		return false;
	}

	return true;
}

DTTR_MODS_CLEANUP {
	DTTR_Result result = DTTR_Core_PatchGroupRelease(&patches);
	if (!DTTR_ResultOK(result)) {
		DTTR_MODS_LOG_ERROR(
			mod_ctx, "ps1-controls: cleanup failed: %s (%s)",
			DTTR_StatusName(result.status),
			result.message ? result.message : "no detail"
		);
	}
}
