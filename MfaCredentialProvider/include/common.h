#pragma once
#include "helpers.h"

// The indexes of each of the fields in our credential provider's tiles.
enum MFA_FIELD_ID
{
	MFI_TILEIMAGE = 0,
	MFI_LABEL = 1,
	MFI_LARGE_TEXT = 2,
	MFI_USERNAME = 3,
	MFI_PASSWORD = 4,
	MFI_OTP = 5,
	MFI_TRY_AGAIN = 6,
	MFI_SUBMIT_BUTTON = 7,
	MFI_NUM_FIELDS = 8,
};

// The first value indicates when the tile is displayed (selected, not selected)
// the second indicates things like whether the field is enabled, whether it has key focus, etc.
struct FIELD_STATE_PAIR
{
	CREDENTIAL_PROVIDER_FIELD_STATE cpfs;
	CREDENTIAL_PROVIDER_FIELD_INTERACTIVE_STATE cpfis;
};

// These two arrays are seperate because a credential provider might
// want to set up a credential with various combinations of field state pairs
// and field descriptors.

// The field state value indicates whether the field is displayed
// in the selected tile, the deselected tile, or both.
// The Field interactive state indicates when
static const FIELD_STATE_PAIR s_rgFieldStatePairs[] =
{
	{ CPFS_DISPLAY_IN_BOTH,            CPFIS_NONE    },    // MFI_TILEIMAGE
	{ CPFS_HIDDEN,                     CPFIS_NONE    },    // MFI_LABEL
	{ CPFS_DISPLAY_IN_BOTH,            CPFIS_NONE    },    // MFI_LARGE_TEXT
	{ CPFS_DISPLAY_IN_SELECTED_TILE,   CPFIS_NONE	 },    // MFI_USERNAME
	{ CPFS_DISPLAY_IN_SELECTED_TILE,   CPFIS_NONE    },    // MFI_PASSWORD
	{ CPFS_DISPLAY_IN_SELECTED_TILE,   CPFIS_NONE    },    // MFI_OTP
	{ CPFS_DISPLAY_IN_SELECTED_TILE,   CPFIS_NONE    },    // MFI_TRY_AGAIN
	{ CPFS_DISPLAY_IN_SELECTED_TILE,   CPFIS_NONE    },    // MFI_SUBMIT_BUTTON

};

// Field descriptors for unlock and logon.
// The first field is the index of the field.
// The second is the type of the field.
// The third is the name of the field, NOT the value which will appear in the field.
static const CREDENTIAL_PROVIDER_FIELD_DESCRIPTOR s_rgCredProvFieldDescriptors[] =
{
	{ MFI_TILEIMAGE,         CPFT_TILE_IMAGE,    nullptr,       CPFG_CREDENTIAL_PROVIDER_LOGO  },
	{ MFI_LABEL,             CPFT_SMALL_TEXT,    nullptr,       CPFG_CREDENTIAL_PROVIDER_LABEL },
	{ MFI_LARGE_TEXT,        CPFT_LARGE_TEXT,    nullptr                                       },
	{ MFI_USERNAME,          CPFT_EDIT_TEXT,     nullptr                                       },
	{ MFI_PASSWORD,          CPFT_PASSWORD_TEXT, nullptr                                       },
	{ MFI_OTP,		         CPFT_PASSWORD_TEXT, nullptr                                       },
	{ MFI_TRY_AGAIN,         CPFT_COMMAND_LINK,  nullptr                                       },
	{ MFI_SUBMIT_BUTTON,     CPFT_SUBMIT_BUTTON, nullptr                                       },
};