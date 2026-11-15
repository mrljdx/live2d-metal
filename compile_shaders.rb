# Compile the variants loaded by CubismShader_Metal for this Xcode destination.
require 'fileutils'
require 'tmpdir'
require 'digest'

sdk, intermediates, destination = ARGV
abort 'Usage: compile_shaders.rb iphoneos|iphonesimulator INTERMEDIATES OUTPUT' unless
  %w[iphoneos iphonesimulator].include?(sdk) && intermediates && destination

sources = File.join(__dir__, 'CubismShaders')
colors = %w[Normal Add AddGlow Darken Multiply ColorBurn LinearBurn Lighten Screen ColorDodge Overlay SoftLight HardLight LinearLight Hue Color]
alphas = %w[Over Atop Out ConjointOver DisjointOver]
jobs = %w[MetalShaders VertShaderSrcBlend VertShaderSrcMaskedBlend].map { |name| [name, name, []] }
%w[FragShaderSrcBlend FragShaderSrcMaskBlend FragShaderSrcMaskInvertedBlend
   FragShaderSrcPremultipliedAlphaBlend FragShaderSrcMaskPremultipliedAlphaBlend
   FragShaderSrcMaskInvertedPremultipliedAlphaBlend].each do |name|
  colors.each_with_index do |color, c|
    alphas.each_with_index do |alpha, a|
      next if c.zero? && a.zero?
      jobs << [name, name + color + alpha, ["-DCSM_COLOR_BLEND_MODE=#{c}", "-DCSM_ALPHA_BLEND_MODE=#{a}"]]
    end
  end
end

# Build only when the SDK, toolchain, deployment target, or sources change.
digest = Digest::SHA256.new
[__FILE__, *Dir[File.join(sources, '*')].sort].each { |path| digest << File.binread(path) }
%w[DEVELOPER_DIR XCODE_PRODUCT_BUILD_VERSION SDK_PRODUCT_BUILD_VERSION SDKROOT IPHONEOS_DEPLOYMENT_TARGET].each do |key|
  digest << ENV[key].to_s << "\0"
end
digest << sdk
signature = digest.hexdigest
FileUtils.mkdir_p(intermediates)
stamp = File.join(intermediates, 'signature')
complete = jobs.all? { |_, name, _| File.size?(File.join(destination, name + '.metallib')) }
exit if complete && File.file?(stamp) && File.read(stamp) == signature

Dir.mktmpdir('compile-', intermediates) do |stage|
  output = File.join(stage, 'metallibs')
  FileUtils.mkdir_p(output)
  pending = Queue.new
  jobs.each { |job| pending << job }
  workers = Array.new([ENV.fetch('HOST_RESOURCES_AVAILABLE_ACTIVE_PROCESSOR_COUNT', '4').to_i.clamp(1, 8), jobs.size].min) do
    Thread.new do
      loop do
        job = begin
          pending.pop(true)
        rescue ThreadError
          break
        end
        source, name, defines = job
        air = File.join(stage, name + '.air')
        lib = File.join(output, name + '.metallib')
        target = sdk == 'iphoneos' ? 'ios' : 'ios-simulator'
        minimum = "-m#{target}-version-min=#{ENV.fetch('IPHONEOS_DEPLOYMENT_TARGET', '15.0')}"
        raise "Metal compilation failed for #{name}" unless system('xcrun', '--sdk', sdk, 'metal', minimum, *defines, '-c', File.join(sources, source + '.metal'), '-o', air)
        raise "Metal link failed for #{name}" unless system('xcrun', '--sdk', sdk, 'metallib', air, '-o', lib)
      end
    end
  end
  workers.each(&:value)
  FileUtils.mkdir_p(destination)
  FileUtils.cp(Dir[File.join(output, '*.metallib')], destination)
  FileUtils.touch(File.dirname(destination))
  File.write(stamp, signature)
end
