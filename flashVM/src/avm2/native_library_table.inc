/* Copyright (c) 2026 bhgv
 * EN: Qualified names and exact native reference types for this library group.
 * RU: Полные имена и точные нативные типы ссылок этой группы библиотеки.
 */
const LibraryClass LibraryClasses[] = {
    {NativeNamespace, NamespaceValueType, PublicPackage, "Namespace"},
    {NativeQName, QNameValueType, PublicPackage, "QName"},
    {NativeStackFrame, StackFrameType, SamplerPackage, "flash.sampler::StackFrame"},
    {NativeSample, SampleType, SamplerPackage, "flash.sampler::Sample"},
    {NativeNewObjectSample, NewObjectSampleType, SamplerPackage, "flash.sampler::NewObjectSample"},
    {NativeDeleteObjectSample, DeleteObjectSampleType, SamplerPackage, "flash.sampler::DeleteObjectSample"},
    {NativeContextMenu, ContextMenuType, UiPackage, "flash.ui::ContextMenu"},
    {NativeApplicationDomain, ApplicationDomainType, SystemPackage, "flash.system::ApplicationDomain"},
    {NativeSecurityDomain, SecurityDomainType, SystemPackage, "flash.system::SecurityDomain"},
    {NativeLoaderContext, LoaderContextType, SystemPackage, "flash.system::LoaderContext"},
    {NativeKeyboard, AnyType, UiPackage, "flash.ui::Keyboard"},
    {NativeMouse, AnyType, UiPackage, "flash.ui::Mouse"},
    {NativeSystem, AnyType, SystemPackage, "flash.system::System"},
    {NativeCapabilities, AnyType, SystemPackage, "flash.system::Capabilities"},
    {NativeFSCommand, AnyType, SystemPackage, "flash.system::FSCommand"},
    {NativeAccessibility, AnyType, AccessibilityPackage, "flash.accessibility::Accessibility"},
};
const LibraryFunction LibraryFunctions[] = {
    {NativeClearSamples, SamplerPackage, "clearSamples", 0, 0},
    {NativeStartSampling, SamplerPackage, "startSampling", 0, 0},
    {NativePauseSampling, SamplerPackage, "pauseSampling", 0, 0},
    {NativeStopSampling, SamplerPackage, "stopSampling", 0, 0},
    {NativeGetSamples, SamplerPackage, "getSamples", 0, 0},
    {NativeGetSampleCount, SamplerPackage, "getSampleCount", 0, 0},
    {NativeGetSize, SamplerPackage, "getSize", 1, 1},
    {NativeGetMemberNames, SamplerPackage, "getMemberNames", 1, 2},
    {NativeGetInvocationCount, SamplerPackage, "getInvocationCount", 2, 2},
    {NativeGetGetterInvocationCount, SamplerPackage, "getGetterInvocationCount", 2, 2},
    {NativeGetSetterInvocationCount, SamplerPackage, "getSetterInvocationCount", 2, 2},
    {NativeIsGetterSetter, SamplerPackage, "isGetterSetter", 2, 2},
    {NativeSamplerInvocationCount, SamplerPackage, "_getInvocationCount", 3, 3},
    {NativeFscommand, SystemPackage, "fscommand", 1, 2},
    {NativeNavigateToURL, NetPackage, "navigateToURL", 1, 2},
};
