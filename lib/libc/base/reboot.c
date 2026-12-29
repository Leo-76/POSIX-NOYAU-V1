int reboot(int demande)
{
    return (int)S3(reboot, REBOOT_MAGIE, REBOOT_MAGIE2, (u32)demande);
}
