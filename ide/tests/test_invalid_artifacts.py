from support import BuildCase


# Group related build scenarios with independent temporary ownership.
class TestInvalidartifacts(BuildCase):
    # Verify signature and declared length without publishing an invalid build.
    def test_signature_and_declared_length(self):
        for stage in ["object", "link"]:
            self.configure(malformed=stage)
            self.rejected(self.build(), stage)

    # Verify declared length mismatch without publishing an invalid build.
    def test_declared_length_mismatch(self):
        for uncompressed in (True, False):
            with self.subTest(uncompressed=uncompressed):
                self.configure(bad_length=True, uncompressed=uncompressed)
                self.rejected(self.build(), "link")

    def test_truncated_zlib_stream(self):
        self.configure(truncated_zlib=True)
        self.rejected(self.build(), "link")
