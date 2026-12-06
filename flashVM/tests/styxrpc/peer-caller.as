// Copyright (c) 2026 bhgv
// EN: Import live module methods and exchange registered messages with a peer.
// RU: Импортировать методы живого модуля и обменяться сообщениями с другой FlashVM.


// EN: Verify connection, call exact exports and dispatch the registered UniBus reply.
// RU: Проверить соединение, вызвать точные экспорты и доставить ответ UniBus.
function onEnterFrame() {
    if (!peerReady) {
        peerFile = styxrpc.stat("mounted/peer.dis");
        peerStatus = peerFile.join(",");
        if (!peerStatus.indexOf("0,")) {
            peerIntImportText = "magnitude";
            peerIntImport = peerIntImportText.split(",");
            peerRealImportText = "realMagnitude,managed";
            peerRealImport = peerRealImportText.split(",");
            peerRealLength = peerRealImport.push(1147267322 + 2000000000, "(fs)", "(f)");
            peerGraphImportText = "graphMagnitude,graph";
            peerGraphImport = peerGraphImportText.split(",");
            peerGraphLength = peerGraphImport.push(663077686, "(fr[r[i]])", "(f)");
            peerModule = styxrpc.loadModule("/mounted/peer.dis", peerIntImport, peerRealImport, peerGraphImport);
            peerResult = peerModule.magnitude(0 - 12);
            peerReal = peerModule.realMagnitude(0 - 25 / 2, "signed");
            peerEmptyText = "";
            peerLeaf = peerEmptyText.split("");
            peerBox = peerEmptyText.split("");
            peerLeafLength = peerLeaf.push(43);
            peerBoxLength = peerBox.push(peerLeaf);
            peerGraph = peerModule.graphMagnitude(0 - 29 / 2, peerBox);
            peerImage = os.open("mounted/peer.dis");
            peerAutoModule = peerImage.load();
            peerImageClosed = peerImage.close();
            peerAutoGraph = peerAutoModule.graphMagnitude(0 - 31 / 2, peerBox);
            peerCall = vfs.call("mounted/peer.dis", "magnitude", [0 - 8]);
            peerTypedCall = vfs.call("mounted/peer.dis", "realMagnitude", [0 - 25 / 2, "signed"]);
            peerGraphCall = vfs.call("mounted/peer.dis", "graphMagnitude", [0 - 29 / 2, peerBox]);
            peerVar = styxrpc.intVariable("/mounted/peer.dis/.var/count", true);
            peerBefore = peerVar.value;
            peerRefQueue = channel.create("ref", 1);
            peerRefSent = peerRefQueue.send(ref peerVar.value);
            var bindings = []; // Keep the received ref in a writable field.
            bindings.peerAlias = peerRefQueue.recv();
            bindings.peerAlias = 77;
            peerReadBack = bindings.peerAlias;
            peerObserver = styxrpc.intVariable("/mounted/peer.dis/.var/count", false);
            peerRemoteAfter = peerObserver.value;
            peerHidden = styxrpc.stat("mounted/peer.dis/.var/count");
            peerHiddenText = peerHidden.join(",");
            peerCreditText = "_inferno.credit";
            peerCredit = peerCreditText.split(",");
            peerCreditLength = peerCredit.push(1, 47, "onPeerCredit");
            peerFrameText = "_inferno.fvd1";
            peerFrame = peerFrameText.split(",");
            peerFrameLength = peerFrame.push(1, 0, "onPeerFrame");
            peerMessages = styxrpc.openMessages(".unibus", peerCredit, peerFrame);
            peerEmptyPayloadText = "";
            peerEmptyPayload = peerEmptyPayloadText.split("");
            peerQueued = peerMessages.send("_inferno.credit", 1, peerEmptyPayload);
            peerReady = true;
        }
    }
    if (peerReady) {
        if (!peerDone) {
            peerRead = peerMessages.pump(_root);
            if (peerRecvFrame) {
                if (peerRecvCredit) {
                    peerResultText = "[" + peerResult + "," + peerReal + "," + peerGraph + "," + peerAutoGraph + "," + peerCall + "," + peerQueued + "," + peerBefore + "," + peerReadBack + "," + peerRemoteAfter + "]";
                    if (!peerHiddenText.indexOf("1,") * !(peerTypedCall - peerReal) * !(peerGraphCall - peerGraph)) {
                        if (!peerResultText.indexOf("[12,12.5,14.5,15.5,8,0,41,77,77]")) {
                            peerClosed = peerMessages.close();
                            peerClosedAgain = peerMessages.close();
                            peerReported = _root.reportPeerResult();
                            peerDone = true;
                        }
                    }
                }
            }
        }
    }
}
