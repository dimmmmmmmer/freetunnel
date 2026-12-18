"""Regression tests for the macOS installer probes, with no VPN or disk changes."""
import errno
from subprocess import CalledProcessError, CompletedProcess  # nosec B404 - result fixtures only
import unittest
from unittest.mock import AsyncMock, patch

import eject_dmg
import portable_vpn as vpn


class Startup(unittest.IsolatedAsyncioTestCase):
    async def probe(self, errors, route="utun4", mac=True, dns=vpn.TUN_DNS):
        with (patch.object(vpn, "MAC", mac),
              patch.object(vpn.asyncio, "open_connection", side_effect=errors),
              patch.object(vpn.asyncio, "sleep", new_callable=AsyncMock),
              patch.object(vpn, "interface", return_value=route),
              patch.object(vpn, "macos_dns_servers", return_value=dns)):
            return await vpn.connect_probe("utun4")

    async def test_initial_refusal(self):
        self.assertEqual(await self.probe([ConnectionRefusedError(), "connected"]), "connected")

    async def test_persistent_or_unrelated_errors(self):
        with self.assertRaises(ConnectionRefusedError):
            await self.probe([ConnectionRefusedError()] * 9)
        with self.assertRaises(ConnectionRefusedError):
            await self.probe([ConnectionRefusedError()], mac=False)
        with self.assertRaises(ConnectionResetError):
            await self.probe([ConnectionResetError()])

    async def test_lost_tunnel_or_dns(self):
        for changed in (dict(route="en0"), dict(dns=())):
            with self.assertRaisesRegex(RuntimeError, "route or DNS lost"):
                await self.probe([ConnectionRefusedError()], **changed)


class Eject(unittest.TestCase):
    def detach(self, codes, mounted=True):
        results = [CompletedProcess([], code) for code in codes]
        with (patch.object(eject_dmg.subprocess, "run", side_effect=results) as run,
              patch.object(eject_dmg.time, "sleep"),
              patch.object(eject_dmg.os.path, "ismount", return_value=mounted)):
            eject_dmg.eject("/test")
            return run.call_count

    def test_transient_busy(self):
        self.assertEqual(self.detach([errno.EBUSY, 0]), 2)
        self.assertEqual(self.detach([errno.EBUSY], mounted=False), 1)

    def test_persistent_busy_and_other_errors_fail(self):
        for codes in ([errno.EBUSY] * 5, [errno.EPERM]):
            with self.assertRaises(CalledProcessError):
                self.detach(codes)


if __name__ == "__main__":
    unittest.main()
