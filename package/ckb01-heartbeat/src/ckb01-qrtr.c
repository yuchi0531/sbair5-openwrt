// SPDX-License-Identifier: GPL-2.0
/*
 * ckb01-qrtr - minimal read-only QRTR service discovery & QMI probe tool.
 *
 * Usage:
 *   ckb01-qrtr list   - list QRTR services exposed by modem (AF_QIPCRTR)
 *   ckb01-qrtr probe  - list services and run read-only DMS/UIM/NAS QMI queries
 */
#include <ctype.h>
#include <endian.h>
#include <errno.h>
#include <linux/qrtr.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#ifndef AF_QIPCRTR
#define AF_QIPCRTR 42
#endif

struct svc_entry {
	uint32_t service;
	uint32_t instance;
	uint32_t node;
	uint32_t port;
};

static const char *svc_name(uint32_t id)
{
	switch (id) {
	case 1: return "WDS";
	case 2: return "DMS";
	case 3: return "NAS";
	case 4: return "QOS";
	case 5: return "WMS";
	case 6: return "PDS";
	case 7: return "AUTH";
	case 8: return "AT";
	case 9: return "VOICE";
	case 11: return "UIM";
	case 12: return "PBM";
	case 15: return "TEST";
	case 16: return "LOC";
	case 17: return "SAR";
	case 20: return "TS";
	case 21: return "TMD";
	case 22: return "WDA";
	case 24: return "CSVT";
	case 25: return "QCMAP";
	case 26: return "IMSP";
	case 27: return "IMSVT";
	case 28: return "IMSA";
	case 29: return "COEX";
	case 30: return "PDC";
	case 34: return "DSD";
	case 36: return "RMS";
	case 42: return "FOTA";
	case 49: return "DFS";
	case 54: return "IPA";
	case 66: return "DPM";
	default: return "UNKNOWN";
	}
}

static int qrtr_list_services(struct svc_entry *out, int max_out)
{
	struct sockaddr_qrtr sq;
	socklen_t sl = sizeof(sq);
	struct qrtr_ctrl_pkt pkt;
	int fd, n = 0;

	fd = socket(AF_QIPCRTR, SOCK_DGRAM, 0);
	if (fd < 0) {
		perror("socket(AF_QIPCRTR)");
		return -1;
	}

	memset(&sq, 0, sizeof(sq));
	if (getsockname(fd, (struct sockaddr *)&sq, &sl) < 0) {
		perror("getsockname");
		close(fd);
		return -1;
	}

	memset(&pkt, 0, sizeof(pkt));
	pkt.cmd = htole32(QRTR_TYPE_NEW_LOOKUP);
	pkt.server.service = 0;
	pkt.server.instance = 0;

	sq.sq_port = QRTR_PORT_CTRL;
	if (sendto(fd, &pkt, sizeof(pkt), 0, (struct sockaddr *)&sq, sizeof(sq)) < 0) {
		perror("sendto(NEW_LOOKUP)");
		close(fd);
		return -1;
	}

	for (;;) {
		struct pollfd pfd = { .fd = fd, .events = POLLIN };
		struct qrtr_ctrl_pkt resp;
		ssize_t r;

		if (poll(&pfd, 1, 1500) <= 0)
			break;
		r = recv(fd, &resp, sizeof(resp), 0);
		if (r < (ssize_t)sizeof(resp))
			continue;
		if (le32toh(resp.cmd) != QRTR_TYPE_NEW_SERVER)
			continue;
		uint32_t svc = le32toh(resp.server.service);
		uint32_t inst = le32toh(resp.server.instance);
		uint32_t node = le32toh(resp.server.node);
		uint32_t port = le32toh(resp.server.port);
		if (svc == 0 && inst == 0 && node == 0 && port == 0)
			break;
		if (n < max_out) {
			out[n].service = svc;
			out[n].instance = inst;
			out[n].node = node;
			out[n].port = port;
			n++;
		}
	}

	close(fd);
	return n;
}

static void dump_tlvs(const uint8_t *buf, size_t len)
{
	size_t off = 7; /* QMI header: flags(1) txn(2) msgid(2) tlv_len(2) */

	if (len < 7) {
		printf("  (short response: %zu bytes)\n", len);
		return;
	}
	uint16_t msgid = buf[3] | (buf[4] << 8);
	uint16_t tlv_len = buf[5] | (buf[6] << 8);
	printf("  resp msgid=0x%04x len=%u (total=%zu)\n", msgid, tlv_len, len);

	while (off + 3 <= len) {
		uint8_t type = buf[off];
		uint16_t tlen = buf[off + 1] | (buf[off + 2] << 8);
		off += 3;
		if (off + tlen > len)
			break;
		printf("  TLV 0x%02x (%u B):", type, tlen);
		int printable = (tlen > 0);
		for (uint16_t i = 0; i < tlen; i++) {
			if (!isprint(buf[off + i]) && buf[off + i] != '\0') {
				printable = 0;
				break;
			}
		}
		if (printable) {
			printf(" \"%.*s\"", (int)tlen, (const char *)(buf + off));
		} else {
			for (uint16_t i = 0; i < tlen && i < 48; i++)
				printf(" %02x", buf[off + i]);
			if (tlen > 48)
				printf(" ...");
		}
		putchar('\n');
		off += tlen;
	}
}

static void qmi_query(uint32_t node, uint32_t port, uint16_t msgid, const char *label)
{
	struct sockaddr_qrtr dst;
	uint8_t req[7] = {
		0x00, /* request */
		0x01, 0x00, /* txn id = 1 */
		(uint8_t)(msgid & 0xff), (uint8_t)(msgid >> 8),
		0x00, 0x00 /* tlv len = 0 */
	};
	uint8_t resp[2048];
	struct pollfd pfd;
	int fd;

	printf("=== QMI %s (node=%u port=%u msgid=0x%04x) ===\n", label, node, port, msgid);
	fd = socket(AF_QIPCRTR, SOCK_DGRAM, 0);
	if (fd < 0) {
		perror("  socket");
		return;
	}
	memset(&dst, 0, sizeof(dst));
	dst.sq_family = AF_QIPCRTR;
	dst.sq_node = node;
	dst.sq_port = port;

	if (sendto(fd, req, sizeof(req), 0, (struct sockaddr *)&dst, sizeof(dst)) < 0) {
		perror("  sendto");
		close(fd);
		return;
	}
	pfd.fd = fd;
	pfd.events = POLLIN;
	if (poll(&pfd, 1, 3000) <= 0) {
		printf("  timeout (no reply within 3s)\n");
		close(fd);
		return;
	}
	ssize_t r = recv(fd, resp, sizeof(resp), 0);
	if (r < 0)
		perror("  recv");
	else
		dump_tlvs(resp, (size_t)r);
	close(fd);
}

int main(int argc, char **argv)
{
	struct svc_entry svcs[128];
	int do_probe = (argc > 1 && strcmp(argv[1], "probe") == 0);
	int count = qrtr_list_services(svcs, 128);

	if (count < 0)
		return 1;

	printf("QRTR services found: %d\n", count);
	for (int i = 0; i < count; i++) {
		printf("  svc=%3u (%-7s) inst=0x%08x node=%u port=%u\n",
		       svcs[i].service, svc_name(svcs[i].service),
		       svcs[i].instance, svcs[i].node, svcs[i].port);
	}

	if (!do_probe)
		return 0;

	for (int i = 0; i < count; i++) {
		if (svcs[i].service == 2) { /* DMS */
			qmi_query(svcs[i].node, svcs[i].port, 0x0021, "DMS_GET_MFR");
			qmi_query(svcs[i].node, svcs[i].port, 0x0022, "DMS_GET_MODEL");
			qmi_query(svcs[i].node, svcs[i].port, 0x0023, "DMS_GET_REV");
			qmi_query(svcs[i].node, svcs[i].port, 0x0025, "DMS_GET_IDS");
			qmi_query(svcs[i].node, svcs[i].port, 0x002d, "DMS_GET_OP_MODE");
			break;
		}
	}
	for (int i = 0; i < count; i++) {
		if (svcs[i].service == 11) { /* UIM */
			qmi_query(svcs[i].node, svcs[i].port, 0x002f, "UIM_GET_CARD_STATUS");
			break;
		}
	}
	for (int i = 0; i < count; i++) {
		if (svcs[i].service == 3) { /* NAS */
			qmi_query(svcs[i].node, svcs[i].port, 0x0024, "NAS_GET_SERVING_SYSTEM");
			break;
		}
	}
	return 0;
}
