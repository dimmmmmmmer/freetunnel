import importlib.util
import itertools
import json
import os
import re
from pathlib import Path
import subprocess  # nosec B404 - Tests execute repository-owned CI scripts.
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('changes', ROOT / 'scripts/check-android-changes.py')
changes = importlib.util.module_from_spec(spec)
spec.loader.exec_module(changes)


class AndroidCiTest(unittest.TestCase):
    def test_android_and_shared_changes_run(self):
        for path in ['android/app/build.gradle', 'android/app/src/main/A.java',
                     '.github/workflows/android-release.yml', '.github/workflows/android.yml',
                     'scripts/run-android-permission-test.sh', 'scripts/check-apk-data.sh',
                     'scripts/check-android-changes.py', 'tests/test_android_ci.py',
                     'tests/fixtures/android-upgrade/UpgradeDeviceTest.kt', 'scripts/stable_releases.py',
                     'qml/pages/Home.qml', 'data/split/example.txt', 'assets/fonts/Inter.ttf',
                     'include/core/ReleaseSigning.h', 'licenses/android/license.txt', 'THIRD_PARTY_NOTICES.md']:
            self.assertTrue(changes.affected([path]), path)
        self.assertTrue(changes.affected([]))
        self.assertTrue(changes.affected(['README.md', 'android/removed.java']))
        self.assertFalse(changes.affected(['README.md', 'USER_GUIDE.md', 'src/app/Backend.cpp']))

    def test_gate_rejects_every_non_successful_required_job(self):
        workflow = (ROOT / '.github/workflows/android.yml').read_text()
        start = workflow.index('          test "$CHANGES" = success')
        body = workflow[start:].split('\n\n', 1)[0]
        script = '\n'.join(line[10:] for line in body.splitlines())
        for results in itertools.product(['success', 'failure', 'cancelled', 'skipped'], repeat=4):
            env = dict(os.environ, CHANGES='success', ANDROID='true', BUILD=results[0], DEVICES=results[1], SIGNING=results[2], CORE=results[3])
            # Command and script come from this repository, not user input.
            result = subprocess.run(['bash', '-c', script], env=env, capture_output=True)  # nosec B603
            self.assertEqual(all(r == 'success' for r in results), result.returncode == 0, results)
        for changed, expected in [('success', 0), ('failure', 1), ('cancelled', 1)]:
            env = dict(os.environ, CHANGES=changed, ANDROID='false', BUILD='skipped', DEVICES='skipped', SIGNING='skipped')
            # Command and script come from this repository, not user input.
            self.assertEqual(expected, subprocess.run(['bash', '-c', script], env=env, capture_output=True).returncode)  # nosec B603

    def test_core_cache_is_exact_and_disabled_for_releases(self):
        workflow = (ROOT / '.github/workflows/android.yml').read_text()
        core = workflow.split('  core:\n', 1)[1].split('  build:\n', 1)[0]
        self.assertIn('if: inputs.gradle-cache-disabled != true', core)
        self.assertNotIn('restore-keys:', core)
        for source in ['android/core-source.json', 'vendor/trusttunnel/*.patch',
                       'scripts/build-trusttunnel-android.sh', 'scripts/export-patched-boringssl.sh',
                       'scripts/android-core-manifest.py']:
            self.assertIn(source, core)
        self.assertIn('      - run: scripts/prepare-trusttunnel-android.sh\n      - uses: actions/upload-artifact', core)

    def test_only_the_build_job_saves_the_gradle_cache(self):
        # Basic caching never overwrites its one entry per build-file hash, so a
        # job that resolves less than the device tests must not be the one to save it.
        workflow = (ROOT / '.github/workflows/android.yml').read_text()
        jobs = workflow.split('\njobs:\n', 1)[1]
        writers = []
        for name, job in re.findall(r'^  ([\w-]+):\n(.*?)(?=^  [\w-]+:\n|\Z)', jobs, re.M | re.S):
            for step in job.split('- uses: ')[1:]:
                if step.startswith('gradle/actions/setup-gradle@'):
                    options = step.split('\n      - ', 1)[0]
                    self.assertIn('cache-provider: basic', options, name)
                    if 'cache-read-only: true' not in options:
                        writers.append(name)
        self.assertEqual(['build'], writers)
        build = jobs.split('\n  build:\n', 1)[1].split('\n  device-tests:\n', 1)[0]
        self.assertIn(':app:assembleDebugAndroidTest', build)
        # And what connectedDebugAndroidTest resolves only with a device, which the task resolves.
        self.assertIn(':app:resolveConnectedTestDependencies', build)
        app = (ROOT / 'android/app/build.gradle').read_text()
        task = app.split("tasks.register('resolveConnectedTestDependencies')", 1)[1].split('\n}\n', 1)[0]
        for needed in ["tasks.named('connectedDebugAndroidTest').get()", "it.name.contains('unified-test-platform')",
                       "'unified-test-platform-gradle-work-action'", 'it.files']:
            self.assertIn(needed, task)
        routing = (ROOT / '.github/workflows/incoming-routing.yml').read_text()
        self.assertIn('cache-provider: basic\n          cache-read-only: true', routing)

    def test_gradle_rides_out_maven_central_rate_limits(self):
        properties = (ROOT / 'android/gradle.properties').read_text().splitlines()
        self.assertIn('systemProp.org.gradle.internal.repository.max.tentatives=6', properties)
        self.assertIn('systemProp.org.gradle.internal.repository.initial.backoff=3000', properties)

    def test_core_mirrors_plugins_and_dependencies_only_in_actions(self):
        builder = (ROOT / 'scripts/build-trusttunnel-android.sh').read_text()
        start = builder.index('if [[ "${GITHUB_ACTIONS:-}"')
        setup = builder[start:builder.index('\nfi\n', start) + 3]
        mirror = '        maven { url = uri("https://maven-central.storage-download.googleapis.com/maven2/") }\n'
        original = ('pluginManagement {\n    repositories {\n        google()\n        mavenCentral()\n'
                    '        gradlePluginPortal()\n    }\n}\n'
                    'dependencyResolutionManagement {\n    repositories {\n        mavenCentral()\n    }\n}\n')
        with tempfile.TemporaryDirectory() as work:
            settings = Path(work) / 'source/platform/android/settings.gradle.kts'
            settings.parent.mkdir(parents=True)
            for actions in ('false', 'true'):
                settings.write_text(original)
                env = dict(os.environ, GITHUB_ACTIONS=actions, work=work)
                subprocess.run(['bash', '-eu', '-c', setup], env=env, check=True)  # nosec B603
                expected = original.replace('        mavenCentral()', mirror + '        mavenCentral()')
                self.assertEqual(settings.read_text(), expected if actions == 'true' else original)

    def test_instrumentation_exit_and_result_are_both_checked(self):
        with tempfile.TemporaryDirectory() as temporary:
            adb = Path(temporary) / 'adb'
            adb.write_text('#!/bin/sh\nprintf "%s\\n" "$FAKE_OUTPUT"\nexit "$FAKE_STATUS"\n')
            adb.chmod(0o755)
            for output, code, passed in [('OK (1 test)', '0', True), ('OK (1 test)\r', '0', True),
                                         ('FAILURES!!!', '0', False), ('OK (1 test)', '1', False),
                                         ('', '0', False), ('OK (0 tests)', '0', False)]:
                env = dict(os.environ, PATH=temporary + ':' + os.environ['PATH'], FAKE_OUTPUT=output, FAKE_STATUS=code)
                # Command and script come from this repository, not user input.
                result = subprocess.run(['bash', str(ROOT / 'scripts/run-android-permission-test.sh')], env=env, capture_output=True)  # nosec B603
                self.assertEqual(passed, result.returncode == 0, (output, code))
                self.assertIn(output.encode(), result.stdout)


class PublishedReleaseTest(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)
        scripts = self.root / 'scripts'
        scripts.mkdir()
        for name in ('stable_releases.py', 'update-android-download.py'):
            (scripts / name).write_bytes((ROOT / 'scripts' / name).read_bytes())
        self.catalog = self.root / 'releases.json'
        self.gradle = self.root / 'android/app/build.gradle'
        self.gradle.parent.mkdir(parents=True)
        self.gradle.write_text("def appVersion = '1.3.11'\n")
        (self.root / 'CMakeLists.txt').write_text('project(FreeTunnel VERSION 1.3.11 LANGUAGES CXX)\n')
        self.readme = self.root / 'README.md'
        self.readme.write_text('[Download APK](stale)')
        self.download = ['python3', str(scripts / 'update-android-download.py')]
        self.select = ['python3', str(scripts / 'stable_releases.py')]

    @staticmethod
    def release(tag, **extra):
        apk = 'freetunnel-' + tag + '.apk'
        asset = apk if tag.startswith('android-') else 'freetunnel-macos-universal.dmg'
        return dict(tag_name=tag, prerelease=False, draft=False, published_at='2026-01-01',
                    assets=[dict(name=asset, state='uploaded', size=100)]) | extra

    def execute(self, args, *, ok=True):
        result = subprocess.run(args, capture_output=True, text=True)  # nosec B603 - repository scripts in a temporary directory
        self.assertEqual(ok, result.returncode == 0, result.stderr)
        return result.stdout.strip()

    def test_platform_version_order_and_pagination(self):
        self.catalog.write_text(json.dumps([
            [self.release('android-1.3.11'), self.release('v1.4.0'), self.release('android-1.3.9'),
             self.release('v1.3.10', prerelease=True), self.release('v1.3.9', draft=True),
             self.release('v1.3.7', published_at=None), self.release('v1.3.8-rc.2')],
            [self.release('v1.3.8', assets=[]), self.release('v1.3.6'), self.release('android-1.3.10'),
             self.release('v1.3.08'), self.release('helper-1.3.10')]]))
        self.assertEqual('1.3.10', self.execute(self.select + ['android', self.catalog]))
        self.assertEqual('1.3.6', self.execute(self.select + ['desktop', self.catalog]))

    def test_no_downgrade_or_incomplete_upload(self):
        self.catalog.write_text(json.dumps([[self.release('android-1.3.11'), self.release('android-1.3.12'),
                                             self.release('android-1.3.10', assets=[]), self.release('v1.3.10')]]))
        self.execute(self.select + ['android', self.catalog], ok=False)
        self.execute(self.download + ['--published', 'android-1.3.11', '--catalog', self.catalog], ok=False)
        self.assertEqual('[Download APK](stale)', self.readme.read_text())

    def test_build_bump_and_publication_are_independent(self):
        released = self.release('android-1.3.10')
        staged = self.release('android-1.3.11', draft=True)
        self.catalog.write_text(json.dumps([[released, staged]]))
        link = self.download + ['--catalog', self.catalog]
        self.execute(link + ['--check'], ok=False)
        self.execute(link + ['--published', released['tag_name']])
        before = self.readme.read_text()
        self.assertIn('/android-1.3.10/freetunnel-android-1.3.10.apk)', before)
        self.execute(self.download + ['1.3.12'])
        self.execute(link + ['--check'])
        self.execute(link + ['--published', staged['tag_name']], ok=False)
        self.assertEqual(before, self.readme.read_text())
        staged['draft'] = False
        self.catalog.write_text(json.dumps([[released, staged]]))
        self.execute(link + ['--check'], ok=False)
        self.execute(link + ['--published', staged['tag_name']])
        self.execute(link + ['--check'])
        self.assertIn('/android-1.3.11/freetunnel-android-1.3.11.apk)', self.readme.read_text())
        self.assertIn("def appVersion = '1.3.12'", self.gradle.read_text())


if __name__ == '__main__':
    unittest.main()
