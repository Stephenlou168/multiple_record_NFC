#include <zephyr/kernel.h>
#include <zephyr/sys/reboot.h>

#include <nfc_t2t_lib.h>
#include <nfc/ndef/msg.h>
#include <nfc/ndef/text_rec.h>
#include <nfc/ndef/uri_rec.h>

#include <dk_buttons_and_leds.h>

#define MAX_REC_COUNT		5
#define NDEF_MSG_BUF_SIZE	256

#define NFC_FIELD_LED		DK_LED1

/* Text message in English with its language code. */
static const uint8_t en_payload[] = { 'H', 'e', 'l', 'l', 'o', ' ', 'W', 'o', 'r', 'l', 'd', '!'};
static const uint8_t en_code[] = {'e', 'n'};

/* Text message in Norwegian with its language code. */
static const uint8_t no_payload[] = { 'H', 'a', 'l', 'l', 'o', ' ', 'V', 'e', 'r', 'd', 'e', 'n', '!'};
static const uint8_t no_code[] = {'N', 'O'};

/* Text message in Khmer with its language code. */
static const uint8_t kh_payload[] = {'\xE1', '\x9E', '\x99', '\xE1', '\x9F', '\x89', '\xE1', '\x9F', '\x85',
									' ', '\xE1', '\x9E', '\xA0', '\xE1', '\x9F', '\x92',
									'\xE1','\x9E','\x9C','\xE1', '\x9E', '\xBB', '\xE1', '\x9E','\x80'};		// យ៉ៅ ហ្វុក
static const uint8_t kh_code[] = {'k', 'h'};

/*Text message in Chinese with its language code. */
static const uint8_t zh_payload[] = { '\xE6', '\x9C', '\x89', '\xE7', '\xA6', '\x8F'};	// 有 = 0xE69C89 福 = 0xE7A68F
static const uint8_t zh_code[] = {'z', 'h'};

static const uint8_t uri_payload[] = {'i','n','s','t','a','g','r','a','m','.','c','o','m'};

/* Buffer used to store an NFC NDEF message. */
static uint8_t ndef_msg_buf[NDEF_MSG_BUF_SIZE];

static void nfc_callback(void *context, nfc_t2t_event_t event, const uint8_t *data, size_t data_length)
{
	ARG_UNUSED(context);
	ARG_UNUSED(data);
	ARG_UNUSED(data_length);

	switch (event)
	{
		case NFC_T2T_EVENT_FIELD_ON:
			dk_set_led_on(NFC_FIELD_LED);
			break;
		case NFC_T2T_EVENT_FIELD_OFF:
			dk_set_led_off(NFC_FIELD_LED);
			break;
		default:
			break;
	}
}

/**
 * @brief Function for encoding the NDEF text message.
 */
static int welcome_msg_encode(uint8_t *buffer, uint32_t *len)
{
	int err;

	/* Create NFC NDEF text record description in English */
	NFC_NDEF_TEXT_RECORD_DESC_DEF(nfc_en_text_rec,
				      UTF_8,
				      en_code,
				      sizeof(en_code),
				      en_payload,
				      sizeof(en_payload));

	/* Create NFC NDEF text record description in Norwegian */
	NFC_NDEF_TEXT_RECORD_DESC_DEF(nfc_no_text_rec,
				      UTF_8,
				      no_code,
				      sizeof(no_code),
				      no_payload,
				      sizeof(no_payload));

	/* Create NFC NDEF text record description in Polish */
	NFC_NDEF_TEXT_RECORD_DESC_DEF(nfc_kh_text_rec,
				      UTF_8,
				      kh_code,
				      sizeof(kh_code),
				      kh_payload,
				      sizeof(kh_payload));
	
	/*Create NDFC NDEF text record decription in Chinese*/
	NFC_NDEF_TEXT_RECORD_DESC_DEF(nfc_zh_text_rec, 
						UTF_8, 
						zh_code, 
						sizeof(zh_code), 
						zh_payload, 
						sizeof(zh_payload));
	
	NFC_NDEF_URI_RECORD_DESC_DEF(nfc_uri_rec,
						NFC_URI_HTTPS_WWW,
						uri_payload,
						sizeof(uri_payload));

	/* Create NFC NDEF message description, capacity - MAX_REC_COUNT records */
	NFC_NDEF_MSG_DEF(nfc_text_msg, MAX_REC_COUNT);

	/* Add text records to NDEF text message */
	err = nfc_ndef_msg_record_add(&NFC_NDEF_MSG(nfc_text_msg), &NFC_NDEF_TEXT_RECORD_DESC(nfc_en_text_rec));
	if (err < 0)
	{
		printk("Cannot add first record!\n");
		return err;
	}
	err = nfc_ndef_msg_record_add(&NFC_NDEF_MSG(nfc_text_msg), &NFC_NDEF_TEXT_RECORD_DESC(nfc_no_text_rec));
	if (err < 0)
	{
		printk("Cannot add second record!\n");
		return err;
	}
	err = nfc_ndef_msg_record_add(&NFC_NDEF_MSG(nfc_text_msg), &NFC_NDEF_TEXT_RECORD_DESC(nfc_kh_text_rec));
	if (err < 0)
	{
		printk("Cannot add third record!\n");
		return err;
	}
	err = nfc_ndef_msg_record_add(&NFC_NDEF_MSG(nfc_text_msg), &NFC_NDEF_TEXT_RECORD_DESC(nfc_zh_text_rec));
	if(err < 0)
	{
		printk("Cannot add fourth record!\n");
		return err;
	}

	err = nfc_ndef_msg_record_add(&NFC_NDEF_MSG(nfc_text_msg), &NFC_NDEF_URI_RECORD_DESC(nfc_uri_rec));
	if(err < 0)
	{
		printk("Cannot add uri message!\n");
	}

	err = nfc_ndef_msg_encode(&NFC_NDEF_MSG(nfc_text_msg), buffer, len);
	if (err < 0)
	{
		printk("Cannot encode message!\n");
	}
	return err;
}

int main(void)
{
	uint32_t len = sizeof(ndef_msg_buf);

	printk("Starting NFC Text Record example\n");

	// Configure LED-pins as outputs
	if (dk_leds_init() < 0)
	{
		printk("Cannot init LEDs!\n");
		goto fail;
	}

	// Setup NFC
	if (nfc_t2t_setup(nfc_callback, NULL) < 0)
	{
		printk("Cannot setup NFC T2T library!\n");
		goto fail;
	}

	// Encode msg
	if (welcome_msg_encode(ndef_msg_buf, &len) < 0)
	{
		printk("Cannot encode message!\n");
		goto fail;
	}

	// Create NFC Payload
	if (nfc_t2t_payload_set(ndef_msg_buf, len) < 0)
	{
		printk("Cannot set payload!\n");
		goto fail;
	}

	// Start sensing NFC
	if (nfc_t2t_emulation_start() < 0)
	{
		printk("Cannot start emulation!\n");
		goto fail;
	}
	printk("NFC configuration done\n");

	return 0;
	return -EIO;
}
