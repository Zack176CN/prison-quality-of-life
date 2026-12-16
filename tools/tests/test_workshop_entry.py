"""Offline packaging rules for the Workshop installer entry."""
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from build_workshop_entry import validate_listing, build


class WorkshopEntryTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.stage = self.root / 'PAQualityOfLife'
        self.stage.mkdir()
        self.manifest = b'Name                 "Prison QoL Manager"\r\n'
        for lang in ('', '.schinese'):
            self.write('Title', lang, 'Prison QoL Manager')
            copy = ('打开模组文件夹 &l=english] Features.zh-CN.md' if lang
                    else 'Open Mods Folder &l=schinese] Features.en.md')
            self.write('Description', lang, 'Prison QoL Manager → -451698453 → Prison QoL.exe ' + copy)

    def write(self, key, lang, content):
        (self.root / f'Workshop {key}{lang}.txt').write_text(content, encoding='utf8')

    def test_localized(self):
        validate_listing(self.stage, self.manifest)

    def test_mixed_copy(self):
        self.write('Description', '', '打开模组文件夹 / Open Mods Folder')
        with self.assertRaisesRegex(ValueError, 'Mixed'):
            validate_listing(self.stage, self.manifest)

    def test_missing_language_switch(self):
        self.write('Description', '.schinese', '打开模组文件夹')
        with self.assertRaisesRegex(ValueError, 'language switch'):
            validate_listing(self.stage, self.manifest)

    def test_comma_is_a_separator_in_stock_preferences(self):
        for lang in ('', '.schinese'):
            with self.subTest(lang=lang):
                self.write('Title', lang, 'Prison QoL | Fixes, Automation')
                with self.assertRaisesRegex(ValueError, 'comma'):
                    validate_listing(self.stage, self.manifest)
                self.write('Title', lang, 'Prison QoL Manager')
        with self.assertRaisesRegex(ValueError, 'comma'):
            validate_listing(self.stage, b'Name "Prison QoL, Manager"')

    def test_stale_path(self):
        self.write('Description', '', '打开模组文件夹 Open Mods Folder Prison QoL.exe ' + r'mods\-451698453\data\prisonqol')
        with self.assertRaisesRegex(ValueError, 'Outdated'):
            validate_listing(self.stage, self.manifest)

    def test_no_duplicate_manager(self):
        nested = self.stage / 'data/prisonqol'
        nested.mkdir(parents=True)
        for folder in (nested, self.stage):
            (folder / 'Prison QoL.exe').write_bytes(b'test')
        with self.assertRaisesRegex(ValueError, 'exactly one'):
            build(self.stage, self.root/'test.mod', self.root/'unused')
        self.assertFalse((self.root/'test.mod').exists())


if __name__ == '__main__':
    unittest.main()
