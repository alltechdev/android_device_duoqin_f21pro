/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

@file:OptIn(ExperimentalSerializationApi::class)

package org.lineageos.updater.data.source.network

import android.os.Build
import kotlinx.serialization.ExperimentalSerializationApi
import kotlinx.serialization.SerialName
import kotlinx.serialization.Serializable
import kotlinx.serialization.json.JsonIgnoreUnknownKeys
import org.lineageos.updater.data.Update
import org.lineageos.updater.deviceinfo.DeviceInfoUtils
import org.lineageos.updater.misc.Constants
import java.io.File
import java.io.IOException

// Commented out fields below are available in production, but not needed in runtime.
// If you wish to uncomment any of them, please update the README.md to indicate that.

@Suppress("PROVIDED_RUNTIME_TOO_LOW")
@Serializable
@JsonIgnoreUnknownKeys
data class NetworkUpdate(
    // @SerialName("date") val date: String,
    @SerialName("datetime") val datetime: Long,
    @SerialName("files") val files: List<NetworkUpdateFile>,
    @SerialName("type") val type: String,
    @SerialName("version") val version: String,
)

@Suppress("PROVIDED_RUNTIME_TOO_LOW")
@Serializable
@JsonIgnoreUnknownKeys
data class NetworkUpdateFile(
    // @SerialName("date") val date: String? = null,
    // @SerialName("datetime") val datetime: Long? = null,
    @SerialName("filename") val filename: String,
    // @SerialName("filepath") val filepath: String,
    @SerialName("os_patch_level") val osPatchLevel: String? = null,
    @SerialName("os_sdk_level") val osSdkLevel: Int? = null,
    @SerialName("ota_property_files") val otaPropertyFiles: String? = null,
    // @SerialName("sha1") val sha1: String,
    @SerialName("sha256") val sha256: String,
    @SerialName("size") val size: Long,
    // @SerialName("type") val type: String? = null,
    @SerialName("url") val url: String,
    @SerialName("f21_edition") val f21Edition: String? = null,
    @SerialName("post_build") val postBuild: String? = null,
    @SerialName("post_build_incremental") val postIncremental: String? = null,
    @SerialName("pre_build") val preBuild: String? = null,
    @SerialName("pre_build_incremental") val preIncremental: String? = null,
    @SerialName("pre_timestamp") val preTimestamp: Long? = null,
)

private data class PackageFileRange(
    val offset: Long,
    val size: Long,
)

private fun String.parsePackageFileRanges() =
    split(",").associate { token ->
        val parts = token.trim().split(":")
        parts[0].trim() to PackageFileRange(
            offset = parts[1].trim().toLong(),
            size = parts[2].trim().toLong(),
        )
    }

// The first file remains a full OTA for older clients. Never infer edition from
// the mutable feed URL. An unusable or ambiguous delta leaves the full ZIP selected.
internal fun NetworkUpdate.selectFile(
    edition: String?,
    fingerprint: String,
    incremental: String,
    timestamp: Long,
): NetworkUpdateFile {
    val full = files.firstOrNull() ?: throw IOException("Missing full OTA")
    if (full.preBuild != null || full.preIncremental != null || full.preTimestamp != null) {
        throw IOException("Expected a full OTA first")
    }
    if (full.f21Edition == null && full.postBuild == null && full.postIncremental == null) {
        return full
    }
    if ((edition != "vanilla" && edition != "gapps") || full.f21Edition != edition) {
        throw IOException("OTA edition mismatch")
    }
    if (full.postBuild.isNullOrBlank() || full.postIncremental.isNullOrBlank() ||
        fingerprint.isBlank() || incremental.isBlank() || timestamp <= 0 || timestamp >= datetime
    ) {
        return full
    }

    return files.singleOrNull { file ->
        file.f21Edition == edition &&
            file.preBuild == fingerprint &&
            file.preIncremental == incremental &&
            file.preTimestamp == timestamp &&
            file.postBuild == full.postBuild &&
            file.postIncremental == full.postIncremental &&
            file.osSdkLevel == full.osSdkLevel &&
            file.osPatchLevel == full.osPatchLevel &&
            file.size > 0 && file.url.startsWith("https://") &&
            file.sha256 != full.sha256 && file.filename != full.filename && file.url != full.url
    }?.takeIf { it.size < full.size } ?: full
}

fun NetworkUpdate.toUpdate(): Update {
    val file = if (Build.DEVICE == "f21pro") {
        val edition = if (files.firstOrNull()?.f21Edition != null) {
            File("/system/etc/f21-ota-edition").readText().removeSuffix("\n")
        } else {
            null
        }
        selectFile(
            edition,
            Build.FINGERPRINT,
            DeviceInfoUtils.buildVersionIncremental,
            DeviceInfoUtils.buildDateTimestamp,
        )
    } else {
        files[0]
    }
    val packageFileRanges = file.otaPropertyFiles?.parsePackageFileRanges().orEmpty()
    val payloadMetadataRange = packageFileRanges[Constants.AB_PAYLOAD_METADATA_PATH]
    val payloadRange = packageFileRanges[Constants.AB_PAYLOAD_BIN_PATH]
    val payloadPropertiesRange = packageFileRanges[Constants.AB_PAYLOAD_PROPERTIES_PATH]

    return Update(
        downloadId = file.sha256,
        name = file.filename,
        timestamp = datetime,
        type = type,
        fileSize = file.size,
        downloadUrl = file.url,
        version = version,
        osPatchLevel = file.osPatchLevel,
        osSdkLevel = file.osSdkLevel ?: 0,
        payloadMetadataOffset = payloadMetadataRange?.offset,
        payloadMetadataSize = payloadMetadataRange?.size,
        payloadOffset = payloadRange?.offset,
        payloadSize = payloadRange?.size,
        payloadPropertiesOffset = payloadPropertiesRange?.offset,
        payloadPropertiesSize = payloadPropertiesRange?.size,
        isAvailableOnline = true,
    )
}
