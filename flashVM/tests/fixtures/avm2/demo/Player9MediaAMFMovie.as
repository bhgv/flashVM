// Copyright (c) 2026 bhgv
// EN: Exercise Player 9 media, authored text and guest AMF3 serialization.
// RU: Проверить медиа, авторский текст и пользовательскую сериализацию AMF3.
package demo
{
    import flash.display.MovieClip;
    import flash.media.Video;
    import flash.net.ObjectEncoding;
    import flash.net.registerClassAlias;
    import flash.text.StaticText;
    import flash.text.TextSnapshot;
    import flash.utils.ByteArray;
    import flash.utils.getQualifiedClassName;

    public class Player9MediaAMFMovie extends MovieClip
    {
        public function Player9MediaAMFMovie()
        {
            var video:Video = new Video(160, 90);
            video.deblocking = 2;
            video.smoothing = true;
            video.attachNetStream(null);
            video.attachCamera(null);
            video.clear();
            addChild(video);
            trace("video|" + video.width + "|" + video.height + "|" + video.videoWidth + "|" +
                video.videoHeight + "|" + video.deblocking + "|" + video.smoothing + "|" + (video.parent === this));
            runAMF();
            addFrameScript(0, authoredText);
        }

        private function authoredText():void
        {
            var text:StaticText = getChildAt(0) as StaticText;
            var snap:TextSnapshot = textSnapshot;
            snap.setSelected(1, 3, true);
            trace("static|" + text.text.split("\n").join("/") + "|" + snap.charCount + "|" +
                snap.getText(0, snap.charCount, true).split("\n").join("/") + "|" +
                snap.getSelectedText(true).split("\n").join("/") + "|" +
                snap.findText(0, "BC", false) + "|" + snap.getSelected(1, 3) + "|" + snap.getSelected(0, 1));
            var runs:Array = snap.getTextRunInfo(1, 2);
            trace("static runs", runs.length, runs[0].font, runs[0].height, runs[0].indexInRun,
                runs[0].matrix_tx, runs[0].matrix_ty, runs[0].color, runs[0].selected,
                runs[1].indexInRun, runs[1].matrix_ty, runs[1].corner3y, runs[1].selected);
            trace("static hit", snap.hitTestTextNearPos(2, 12), snap.hitTestTextNearPos(6, 12),
                snap.hitTestTextNearPos(2, 31), snap.hitTestTextNearPos(-3, 12, 10),
                snap.hitTestTextNearPos(100, 100, 1), snap.hitTestTextNearPos(100, 100, 200));
            trace("static limits", snap.getTextRunInfo(-20, -1)[0].indexInRun,
                snap.getTextRunInfo(9, 100)[0].indexInRun);
            text.x = 12;
            text.y = 5;
            var later:TextSnapshot = textSnapshot;
            trace("static moved", snap.getTextRunInfo(0, 0)[0].matrix_tx, later.getTextRunInfo(0, 0)[0].matrix_tx,
                later.getTextRunInfo(0, 0)[0].matrix_ty, later.hitTestTextNearPos(14, 17));
        }

        private function runAMF():void
        {
            var bytes:ByteArray = new ByteArray();
            var writer:MediaAMFWriter = new MediaAMFWriter();
            ObjectEncoding.dynamicPropertyWriter = writer;
            var source:Object = { ignored: 17 };
            bytes.writeObject(source);
            ObjectEncoding.dynamicPropertyWriter = null;
            bytes.position = 0;
            var copy:Object = bytes.readObject();
            trace("dynamic|" + getQualifiedClassName(writer.output) + "|" + copy.answer + "|" +
                (copy.self === copy) + "|" + ("ignored" in copy) + "|" + (ObjectEncoding.dynamicPropertyWriter === null));
            try {
                writer.output.writeDynamicProperty("closed", 1);
            } catch (expected:Error) {
                trace("dynamic-closed|" + expected.errorID);
            }

            registerClassAlias("fixture.external", MediaAMFRecord);
            var original:MediaAMFRecord = new MediaAMFRecord();
            original.code = 257;
            original.payload = ["hello", original, { answer: 42 }, { answer: 43 }];
            bytes.length = 0;
            bytes.writeObject(original);
            bytes.writeUTF("tail");
            bytes.position = 0;
            var restored:MediaAMFRecord = bytes.readObject() as MediaAMFRecord;
            trace("external|" + original.viewName + "|" + restored.viewName + "|" + restored.code + "|" +
                restored.payload[0] + "|" + (restored.payload[1] === restored) + "|" +
                restored.payload[2].answer + "|" + restored.payload[3].answer + "|" + bytes.readUTF());
            try {
                restored.input.readByte();
            } catch (expired:Error) {
                trace("input-closed|" + expired.errorID);
            }
        }
    }
}
