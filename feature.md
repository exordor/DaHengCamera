Feature count: 203
  [  1] DeviceVendorName | Type=String | Access=ReadOnly
  [  2] DeviceModelName | Type=String | Access=ReadOnly
  [  3] ProductionCode | Type=String | Access=ReadOnly
  [  4] DeviceVersion | Type=String | Access=ReadOnly
  [  5] DeviceFirmwareVersion | Type=String | Access=ReadOnly
  [  6] DeviceSerialNumber | Type=String | Access=ReadOnly
  [  7] FactorySettingVersion | Type=String | Access=ReadOnly
  [  8] DeviceUserID | Type=String | Access=ReadWrite
  [  9] DeviceReset | Type=Command | Access=WriteOnly
  [ 10] TimestampTickFrequency | Type=Int | Access=ReadOnly
  [ 11] TimestampLatch | Type=Command | Access=WriteOnly
  [ 12] TimestampReset | Type=Command | Access=WriteOnly
  [ 13] TimestampLatchReset | Type=Command | Access=WriteOnly
  [ 14] TimestampLatchValue | Type=Int | Access=ReadOnly
  [ 15] DeviceTemperatureSelector | Type=Enum | Access=ReadWrite
  [ 16] DeviceTemperature | Type=Float | Access=ReadOnly
  [ 17] SensorWidth | Type=Int | Access=ReadOnly
  [ 18] SensorHeight | Type=Int | Access=ReadOnly
  [ 19] SensorShutterMode | Type=Enum | Access=ReadWrite
  [ 20] WidthMax | Type=Int | Access=ReadOnly
  [ 21] HeightMax | Type=Int | Access=ReadOnly
  [ 22] Width | Type=Int | Access=ReadWrite
  [ 23] Height | Type=Int | Access=ReadWrite
  [ 24] OffsetX | Type=Int | Access=ReadWrite
  [ 25] OffsetY | Type=Int | Access=ReadWrite
  [ 26] PixelFormat | Type=Enum | Access=ReadWrite
  [ 27] PixelSize | Type=Enum | Access=ReadOnly
  [ 28] PixelColorFilter | Type=Enum | Access=ReadOnly
  [ 29] TestPatternGeneratorSelector | Type=Enum | Access=ReadWrite
  [ 30] TestPattern | Type=Enum | Access=ReadWrite
  [ 31] BinningHorizontalMode | Type=Enum | Access=ReadWrite
  [ 32] BinningHorizontal | Type=Int | Access=ReadWrite
  [ 33] BinningVerticalMode | Type=Enum | Access=ReadWrite
  [ 34] BinningVertical | Type=Int | Access=ReadWrite
  [ 35] DecimationHorizontal | Type=Int | Access=ReadWrite
  [ 36] DecimationVertical | Type=Int | Access=ReadWrite
  [ 37] ReverseX | Type=Bool | Access=ReadWrite
  [ 38] ReverseY | Type=Bool | Access=ReadWrite
  [ 39] AcquisitionMode | Type=Enum | Access=ReadWrite
  [ 40] AcquisitionStart | Type=Command | Access=WriteOnly
  [ 41] AcquisitionStop | Type=Command | Access=WriteOnly
  [ 42] AcquisitionBurstFrameCount | Type=Int | Access=ReadWrite
  [ 43] AcquisitionStatusSelector | Type=Enum | Access=ReadWrite
  [ 44] AcquisitionStatus | Type=Bool | Access=ReadOnly
  [ 45] TriggerSelector | Type=Enum | Access=ReadWrite
  [ 46] TriggerMode | Type=Enum | Access=ReadWrite
  [ 47] TriggerSource | Type=Enum | Access=ReadWrite
  [ 48] TriggerSoftware | Type=Command | Access=NoAccess
  [ 49] TriggerActivation | Type=Enum | Access=ReadWrite
  [ 50] TriggerDelay | Type=Float | Access=ReadWrite
  [ 51] TriggerFilterRaisingEdge | Type=Float | Access=ReadWrite
  [ 52] TriggerFilterFallingEdge | Type=Float | Access=ReadWrite
  [ 53] ExposureMode | Type=Enum | Access=ReadWrite
  [ 54] ExposureTimeMode | Type=Enum | Access=ReadOnly
  [ 55] ExposureTime | Type=Float | Access=ReadOnly
  [ 56] ExposureOverlapTimeMax | Type=Float | Access=NoAccess
  [ 57] ExposureDelay | Type=Float | Access=ReadWrite
  [ 58] ExposureAuto | Type=Enum | Access=ReadWrite
  [ 59] AutoExposureTimeMin | Type=Float | Access=ReadWrite
  [ 60] AutoExposureTimeMax | Type=Float | Access=ReadWrite
  [ 61] AAROIWidth | Type=Int | Access=ReadWrite
  [ 62] AAROIHeight | Type=Int | Access=ReadWrite
  [ 63] AAROIOffsetX | Type=Int | Access=ReadWrite
  [ 64] AAROIOffsetY | Type=Int | Access=ReadWrite
  [ 65] ExpectedGrayValue | Type=Int | Access=ReadWrite
  [ 66] AcquisitionFrameRateMode | Type=Enum | Access=ReadWrite
  [ 67] AcquisitionFrameRate | Type=Float | Access=ReadWrite
  [ 68] CurrentAcquisitionFrameRate | Type=Float | Access=ReadOnly
  [ 69] LineSelector | Type=Enum | Access=ReadWrite
  [ 70] LineMode | Type=Enum | Access=ReadWrite
  [ 71] LineInverter | Type=Bool | Access=ReadWrite
  [ 72] LineSource | Type=Enum | Access=ReadWrite
  [ 73] LineStatus | Type=Bool | Access=ReadOnly
  [ 74] LineStatusAll | Type=Int | Access=ReadOnly
  [ 75] UserOutputSelector | Type=Enum | Access=ReadWrite
  [ 76] UserOutputValue | Type=Bool | Access=ReadWrite
  [ 77] TimerSelector | Type=Enum | Access=ReadWrite
  [ 78] TimerDuration | Type=Float | Access=ReadWrite
  [ 79] TimerDelay | Type=Float | Access=ReadWrite
  [ 80] TimerTriggerSource | Type=Enum | Access=ReadWrite
  [ 81] CounterSelector | Type=Enum | Access=ReadWrite
  [ 82] CounterEventSource | Type=Enum | Access=ReadWrite
  [ 83] CounterResetSource | Type=Enum | Access=ReadWrite
  [ 84] CounterResetActivation | Type=Enum | Access=ReadWrite
  [ 85] CounterReset | Type=Command | Access=NoAccess
  [ 86] ActionDeviceKey | Type=Int | Access=ReadWrite
  [ 87] ActionQueueSize | Type=Int | Access=ReadOnly
  [ 88] ActionSelector | Type=Int | Access=ReadWrite
  [ 89] ActionGroupMask | Type=Int | Access=ReadWrite
  [ 90] ActionGroupKey | Type=Int | Access=ReadWrite
  [ 91] EventSelector | Type=Enum | Access=ReadWrite
  [ 92] EventNotification | Type=Enum | Access=ReadWrite
  [ 93] EventExposureEnd | Type=Int | Access=NotImpl
  [ 94] EventExposureEndFrameID | Type=Int | Access=NotImpl
  [ 95] EventExposureEndTimestamp | Type=Int | Access=NotImpl
  [ 96] EventBlockDiscard | Type=Int | Access=NotImpl
  [ 97] EventBlockDiscardTimestamp | Type=Int | Access=NotImpl
  [ 98] EventFrameStartOvertrigger | Type=Int | Access=NotImpl
  [ 99] EventFrameStartOvertriggerTimestamp | Type=Int | Access=NotImpl
  [100] EventFrameBurstStartOvertrigger | Type=Int | Access=NotImpl
  [101] EventFrameBurstStartOvertriggerFrameID | Type=Int | Access=NotImpl
  [102] EventFrameBurstStartOvertriggerTimestamp | Type=Int | Access=NotImpl
  [103] EventFrameStartWait | Type=Int | Access=NotImpl
  [104] EventFrameStartWaitTimestamp | Type=Int | Access=NotImpl
  [105] EventFrameBurstStartWait | Type=Int | Access=NotImpl
  [106] EventFrameBurstStartWaitTimestamp | Type=Int | Access=NotImpl
  [107] EventBlockNotEmpty | Type=Int | Access=NotImpl
  [108] EventBlockNotEmptyTimestamp | Type=Int | Access=NotImpl
  [109] EventOverrun | Type=Int | Access=NotImpl
  [110] EventOverrunTimestamp | Type=Int | Access=NotImpl
  [111] EventInternalError | Type=Int | Access=NotImpl
  [112] EventInternalErrorTimestamp | Type=Int | Access=NotImpl
  [113] EventActionLate | Type=Int | Access=NotImpl
  [114] EventActionLateTimestamp | Type=Int | Access=NotImpl
  [115] GainSelector | Type=Enum | Access=ReadWrite
  [116] Gain | Type=Float | Access=ReadOnly
  [117] GainAuto | Type=Enum | Access=ReadWrite
  [118] AutoGainMin | Type=Float | Access=ReadWrite
  [119] AutoGainMax | Type=Float | Access=ReadWrite
  [120] DeadPixelCorrect | Type=Enum | Access=NotImpl
  [121] FixedPatternNoiseCorrectMode | Type=Enum | Access=NotImpl
  [122] GammaEnable | Type=Bool | Access=ReadWrite
  [123] GammaMode | Type=Enum | Access=ReadWrite
  [124] Gamma | Type=Float | Access=NoAccess
  [125] BlackLevelSelector | Type=Enum | Access=ReadWrite
  [126] BlackLevel | Type=Float | Access=ReadWrite
  [127] DigitalShift | Type=Int | Access=ReadWrite
  [128] LUTSelector | Type=Enum | Access=ReadWrite
  [129] LUTEnable | Type=Bool | Access=ReadWrite
  [130] LUTIndex | Type=Int | Access=ReadWrite
  [131] LUTValue | Type=Int | Access=ReadWrite
  [132] LUTValueAll | Type=Buffer | Access=ReadWrite
  [133] ColorTransformationEnable | Type=Bool | Access=ReadWrite
  [134] ColorTransformationMode | Type=Enum | Access=ReadWrite
  [135] ColorTransformationValueSelector | Type=Enum | Access=NoAccess
  [136] ColorTransformationValue | Type=Float | Access=NoAccess
  [137] LightSourcePreset | Type=Enum | Access=ReadWrite
  [138] BalanceRatioSelector | Type=Enum | Access=ReadWrite
  [139] BalanceRatio | Type=Float | Access=ReadOnly
  [140] BalanceWhiteAuto | Type=Enum | Access=ReadWrite
  [141] AWBROIWidth | Type=Int | Access=ReadWrite
  [142] AWBROIHeight | Type=Int | Access=ReadWrite
  [143] AWBROIOffsetX | Type=Int | Access=ReadWrite
  [144] AWBROIOffsetY | Type=Int | Access=ReadWrite
  [145] SaturationMode | Type=Enum | Access=ReadWrite
  [146] Saturation | Type=Int | Access=ReadWrite
  [147] PayloadSize | Type=Int | Access=ReadOnly
  [148] PtpEnable | Type=Bool | Access=ReadWrite
  [149] PtpDataSetLatch | Type=Command | Access=WriteOnly
  [150] PtpStatus | Type=Enum | Access=ReadOnly
  [151] PtpOffsetFromMaster | Type=Int | Access=ReadOnly
  [152] PtpClockID | Type=Int | Access=ReadOnly
  [153] PtpParentClockID | Type=Int | Access=ReadOnly
  [154] PtpGrandmasterClockID | Type=Int | Access=ReadOnly
  [155] AnnounceReceiptTimeout | Type=Int | Access=ReadWrite
  [156] GevVersionMajor | Type=Int | Access=ReadOnly
  [157] GevVersionMinor | Type=Int | Access=ReadOnly
  [158] GevDeviceModeIsBigEndian | Type=Bool | Access=ReadOnly
  [159] GevDeviceModeCharacterSet | Type=Enum | Access=ReadOnly
  [160] GevLinkSpeed | Type=Int | Access=ReadOnly
  [161] GevMACAddress | Type=Int | Access=ReadOnly
  [162] GevSupportedOptionSelector | Type=Enum | Access=ReadWrite
  [163] GevSupportedOption | Type=Bool | Access=ReadOnly
  [164] GevCurrentIPConfigurationLLA | Type=Bool | Access=ReadOnly
  [165] GevCurrentIPConfigurationDHCP | Type=Bool | Access=ReadWrite
  [166] GevCurrentIPConfigurationPersistentIP | Type=Bool | Access=ReadWrite
  [167] GevCurrentIPAddress | Type=Int | Access=ReadOnly
  [168] GevCurrentSubnetMask | Type=Int | Access=ReadOnly
  [169] GevCurrentDefaultGateway | Type=Int | Access=ReadOnly
  [170] GevFirstURL | Type=String | Access=ReadOnly
  [171] GevSecondURL | Type=String | Access=ReadOnly
  [172] GevPersistentIPAddress | Type=Int | Access=ReadWrite
  [173] GevPersistentSubnetMask | Type=Int | Access=ReadWrite
  [174] GevPersistentDefaultGateway | Type=Int | Access=ReadWrite
  [175] GevMessageChannelCount | Type=Int | Access=ReadOnly
  [176] GevStreamChannelCount | Type=Int | Access=ReadOnly
  [177] GevHeartbeatTimeout | Type=Int | Access=ReadWrite
  [178] GevSCPSPacketSize | Type=Int | Access=ReadWrite
  [179] GevSCPD | Type=Int | Access=ReadWrite
  [180] BandwidthReserve | Type=Int | Access=ReadWrite
  [181] GevNumberOfInterfaces | Type=Int | Access=ReadOnly
  [182] EstimatedBandwidth | Type=Int | Access=ReadOnly
  [183] TransferControlMode | Type=Enum | Access=ReadWrite
  [184] TransferOperationMode | Type=Enum | Access=ReadWrite
  [185] TransferBlockCount | Type=Int | Access=ReadWrite
  [186] TransferStart | Type=Command | Access=NoAccess
  [187] FrameBufferOverwriteActive | Type=Bool | Access=ReadWrite
  [188] UserSetSelector | Type=Enum | Access=ReadWrite
  [189] UserSetLoad | Type=Command | Access=WriteOnly
  [190] UserSetSave | Type=Command | Access=NoAccess
  [191] UserSetDefault | Type=Enum | Access=ReadWrite
  [192] ChunkModeActive | Type=Bool | Access=ReadWrite
  [193] ChunkTimestamp | Type=Int | Access=NoAccess
  [194] ChunkFrameID | Type=Int | Access=NoAccess
  [195] ChunkCounterValue | Type=Int | Access=NoAccess
  [196] ChunkTriggerSource | Type=Int | Access=NoAccess
  [197] RemoveParameterLimit | Type=Enum | Access=ReadWrite
  [198] StaticDefectCorrection | Type=Enum | Access=ReadWrite
  [199] SharpnessMode | Type=Enum | Access=ReadWrite
  [200] Sharpness | Type=Float | Access=ReadWrite
  [201] NoiseReductionMode | Type=Enum | Access=NotImpl
  [202] NoiseReduction | Type=Float | Access=NotImpl
  [203] FlatFieldCorrection | Type=Enum | Access=ReadWrite