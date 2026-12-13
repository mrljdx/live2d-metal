Pod::Spec.new do |s|
  s.name             = 'live2d-metal'
  s.version          = '0.1.78'
  s.summary          = 'Live2D Cubism Framework Metal SDK'
  s.description      = 'Live2D Cubism Framework Metal SDK'
  s.homepage         = 'https://github.com/mrljdx/live2d-metal'
  s.license          = { :type => 'MIT' }
  s.author           = { 'Mrljdx' => 'mrljdx@gmail.com' }
  # s.source           = { :path => '.' }
  s.source           = { :git => 'https://github.com/mrljdx/live2d-metal.git', :tag => s.version.to_s }
  s.ios.deployment_target = '15.0'
  # LAppTextureManager in the vendored renderer uses MTKTextureLoader.
  s.frameworks = 'MetalKit'
  s.resource_bundles = { 'Live2DCubismShaders' => ['Shaders'] }
  s.preserve_paths = 'CubismShaders/*', 'compile_shaders.rb'
  s.script_phase = {
    :name => 'Compile Cubism Metal shaders',
    :script => 'set -eu
bundle="${PODS_CONFIGURATION_BUILD_DIR}/live2d-metal/Live2DCubismShaders.bundle"
/usr/bin/ruby "${PODS_TARGET_SRCROOT}/compile_shaders.rb" "${PLATFORM_NAME}" "${DERIVED_FILE_DIR}/CubismShaders" "$bundle/FrameworkMetallibs"',
    :input_files => ['${PODS_TARGET_SRCROOT}/compile_shaders.rb', '${PODS_TARGET_SRCROOT}/CubismShaders'],
    :output_files => ['${PODS_CONFIGURATION_BUILD_DIR}/live2d-metal/Live2DCubismShaders.bundle/FrameworkMetallibs'],
    :always_out_of_date => '1'
  }
  s.vendored_frameworks = 'Live2DCubismCore.xcframework', 'Live2DCubismNative.xcframework', 'Live2DCubismMetal.xcframework'
end
