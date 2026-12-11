/*---
description: TLS certificate path validation (CertificateManager.verify) - path order, extraneous certificates, and the checks a path must pass
flags: [module]
---*/

import CertificateManager from "ssl/cert";
import * as fixture from "./certpath_FIXTURE.js";

const der = Object.fromEntries(Object.entries(fixture).map(([name, base64]) => [name, Uint8Array.fromBase64(base64)]));
const host = "test.example";

function verify(chain, anchors = [der.root], tls_server_name = host) {
	const manager = new CertificateManager({});
	for (const anchor of anchors)
		manager.register(anchor.slice().buffer);
	return manager.verify(chain.map(name => der[name]), {tls_server_name});
}

// ordered paths
assert.sameValue(verify(["leaf", "inter"]), true, "leaf, intermediate");
assert.sameValue(verify(["leaf", "inter", "root"]), true, "leaf, intermediate, root");
assert.sameValue(verify(["direct"]), true, "leaf signed by the trusted root");
assert.sameValue(verify(["leaf"], [der.inter]), true, "leaf signed by a trusted intermediate");
assert.sameValue(verify(["self"], [der.self]), true, "a self-signed leaf that is itself trusted");

// out of order, duplicated, and extraneous certificates (RFC 8446 section 4.4.2)
assert.sameValue(verify(["leaf", "leaf", "inter"]), true, "leaf sent twice");
assert.sameValue(verify(["leaf", "inter", "inter"]), true, "intermediate sent twice");
assert.sameValue(verify(["leaf", "root", "inter"]), true, "root before intermediate");
assert.sameValue(verify(["leaf", "unrelated", "inter"]), true, "an unrelated CA before the intermediate");
assert.sameValue(verify(["leaf", "oldca", "inter"]), true, "an expired CA that is not on the path");
assert.sameValue(verify(["leaf", "rsainter", "inter"]), true, "an RSA CA with the intermediate's name");
assert.sameValue(verify(["leaf", "fakeinter", "inter"]), true, "an impostor with the intermediate's name, then the intermediate");

// paths that must fail
assert.sameValue(verify([]), false, "no certificates");
assert.sameValue(verify(["leaf"]), false, "leaf without its intermediate");
assert.sameValue(verify(["leaf", "unrelated"]), false, "leaf and an unrelated CA");
assert.sameValue(verify(["other", "inter"]), false, "leaf names another host");
assert.sameValue(verify(["inter", "leaf"]), false, "intermediate first");
assert.sameValue(verify(["expired", "inter"]), false, "expired leaf");
assert.sameValue(verify(["forged", "inter"]), false, "forged leaf naming the genuine intermediate");
assert.sameValue(verify(["forged", "fakeinter", "inter"]), false, "forged leaf and its impostor issuer");
assert.sameValue(verify(["forged", "inter", "fakeinter"]), false, "forged leaf, impostor last");
assert.sameValue(verify(["vianoca", "noca", "inter"]), false, "leaf issued by a certificate that is not a CA");
assert.sameValue(verify(["leaf", "rsainter"]), false, "an RSA CA with the intermediate's name only");
assert.sameValue(verify(["cycleaf", "cyca", "cycb"]), false, "CAs that certify each other, with no trusted end");
assert.sameValue(verify(["cycleaf", "cyca", "cycb", "cyca", "cycb"]), false, "the cycle, sent twice");
assert.sameValue(verify(["leaf", "inter"], [der.unrelated]), false, "a different trust anchor");
