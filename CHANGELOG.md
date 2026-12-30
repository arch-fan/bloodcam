# Changelog
All notable changes to this project will be documented in this file. See [conventional commits](https://www.conventionalcommits.org/) for commit guidelines.

- - -
## [v0.3.0](https://github.com/arch-fan/bloodcam/compare/22fb8e82a092829cdaada0dcb8b72e3b4fbb7e5f..v0.3.0) - 2026-12-30
#### Features
- (**packaging**) bring the new versions with the updates of Fedora - ([22fb8e8](https://github.com/arch-fan/bloodcam/commit/22fb8e82a092829cdaada0dcb8b72e3b4fbb7e5f)) - arch-fan
#### Bug Fixes
- (**engine**) measure the engines again after an update - ([4f265a7](https://github.com/arch-fan/bloodcam/commit/4f265a73154c5f9bc0ef61b057bd9c791ceebbb0)) - arch-fan
- (**window**) do not show an old frozen picture in a window that opens - ([54cb503](https://github.com/arch-fan/bloodcam/commit/54cb50355fbacc7043f1ecbbed8a63914e1a155a)) - arch-fan
- (**window**) show every picture of the camera, and not every other one - ([0fd0fe6](https://github.com/arch-fan/bloodcam/commit/0fd0fe645c1133810a0d9cba1778983543048797)) - arch-fan
#### Performance Improvements
- (**camera**) do not look for sums that are too large in each code - ([e790e9d](https://github.com/arch-fan/bloodcam/commit/e790e9d951a8d57b793d621eb6a3ccd8a5526e01)) - arch-fan
- (**camera**) read the JPEG of the camera with the GPU - ([98e23b7](https://github.com/arch-fan/bloodcam/commit/98e23b79683d5941c829c431766d6487379a8af2)) - arch-fan
- (**camera**) put the weights in order as fast in a build for size - ([b71064c](https://github.com/arch-fan/bloodcam/commit/b71064c09200f025dfbeab570516cfa94284f112)) - arch-fan
- (**camera**) get the weights ready with all the cores - ([bfd296c](https://github.com/arch-fan/bloodcam/commit/bfd296c59c7d203c1af031bf3a2a2917f9ae70df)) - arch-fan
- (**camera**) give an NVIDIA GPU whole groups of work - ([837fbbd](https://github.com/arch-fan/bloodcam/commit/837fbbdbf9a049711ce7fe6f1b531cc23247de37)) - arch-fan
- (**camera**) take half of the memory from the GPU - ([f7cad5f](https://github.com/arch-fan/bloodcam/commit/f7cad5fba7353672ac7e7be20ca2d744200cf9ee)) - arch-fan
- (**camera**) record the work of the GPU before the picture comes - ([525605d](https://github.com/arch-fan/bloodcam/commit/525605d16dfd850ea7a6053d23a31a9c72c7ce55)) - arch-fan
- (**camera**) write the picture where the other programs read it - ([1f2238e](https://github.com/arch-fan/bloodcam/commit/1f2238e58aa1e187468b6c7bbcf39de99183a405)) - arch-fan
- (**onnx**) leave the floats of a model where its file has them - ([694f87b](https://github.com/arch-fan/bloodcam/commit/694f87b9fd28137ac4bf4373d127010103ecc0be)) - arch-fan
- (**rvm**) look for a free place for what a convolution has for itself - ([51272d3](https://github.com/arch-fan/bloodcam/commit/51272d3dbc953ab32c4420c6b48a64fe4eb569c8)) - arch-fan
- (**scene**) cut and resize the background picture at once - ([f04f47f](https://github.com/arch-fan/bloodcam/commit/f04f47f16da443fc723dc48ac88d299414f523bb)) - arch-fan
- (**scene**) make the room of the background picture when there is one - ([b6b2311](https://github.com/arch-fan/bloodcam/commit/b6b23118fc5320e00b0995771346c873507062d5)) - arch-fan
- (**voice**) write the steps of the products one by one too - ([694a5d3](https://github.com/arch-fan/bloodcam/commit/694a5d3e39586aea1ac4026b452f87b6d03536c0)) - arch-fan
- (**voice**) write the steps of the curves one by one, not in loops - ([e838805](https://github.com/arch-fan/bloodcam/commit/e838805cd151caf90661020d8f43eaa6fe3c5b1a)) - arch-fan
- (**voice**) join eight products of 8 bits without VNNI, and not four - ([62eb82c](https://github.com/arch-fan/bloodcam/commit/62eb82ca57aae2dbf7036be7feb057abc176b775)) - arch-fan
- (**voice**) count the memory of Good with 8 bits - ([dd3df1e](https://github.com/arch-fan/bloodcam/commit/dd3df1e38b834d299097ed110208586b8f5c8b33)) - arch-fan
- (**voice**) count Best with 8 bits also without VNNI - ([0f6b755](https://github.com/arch-fan/bloodcam/commit/0f6b755a8282191acb04bed871e85ad79db36d9c)) - arch-fan
- (**voice**) leave the processors with AVX2 alone to Blood - ([07027e0](https://github.com/arch-fan/bloodcam/commit/07027e00aced35acdc57b3deb742c43a43ba80d2)) - arch-fan
- (**voice**) round to 8 bits with fewer instructions - ([8c8fbb2](https://github.com/arch-fan/bloodcam/commit/8c8fbb2a1ac511d71036a231c35268e0e1d7b0cd)) - arch-fan
- (**voice**) bring the weights near 3 KB ahead, and not a tile ahead - ([2163165](https://github.com/arch-fan/bloodcam/commit/2163165459c4c7c5f70f89a56b091a739f77593b)) - arch-fan
- (**wgpu**) do not keep the kernels as wgpu read them - ([94934b8](https://github.com/arch-fan/bloodcam/commit/94934b8f0657b61c571ca4a4f64627b74355a47b)) - arch-fan
- (**window**) have one copy of the preview, and not three - ([120f024](https://github.com/arch-fan/bloodcam/commit/120f02450c3a3b93bb6f57f7497dd0fb449b31f3)) - arch-fan
- (**worker**) look for the engines before somebody looks at the camera - ([3ec5e46](https://github.com/arch-fan/bloodcam/commit/3ec5e469fbccdb48a2afca502fc4f31ca0e076fd)) - arch-fan
- give the system the memory that the program has left - ([45372f8](https://github.com/arch-fan/bloodcam/commit/45372f89df06b454d4720c3546b43ccb56730d65)) - arch-fan
#### Documentation
- (**models**) say what the driver of NVIDIA does the first time - ([81d2d7e](https://github.com/arch-fan/bloodcam/commit/81d2d7e0a2b732ffb64748cbafe4f1333b5a8a99)) - arch-fan
- measure the camera and the voice again - ([1c790c2](https://github.com/arch-fan/bloodcam/commit/1c790c26c2becd1702396768f024be84dbe51a7e)) - arch-fan
- say what the build for size costs - ([0b5945c](https://github.com/arch-fan/bloodcam/commit/0b5945ce9ef16ba25d91c89bf5f90a5637f41f31)) - arch-fan
- correct the times of the noise removal - ([f84a8e2](https://github.com/arch-fan/bloodcam/commit/f84a8e21c8f8c8c8d3217c9906c3faa4f9f68453)) - arch-fan

- - -

## [v0.2.0](https://github.com/arch-fan/bloodcam/compare/050034454ae6ff19b9d40f0d688d1a86642a5d4d..v0.2.0) - 2026-12-29
#### Features
- (**camera**) show the virtual camera in PipeWire too - ([37a94f8](https://github.com/arch-fan/bloodcam/commit/37a94f82c113633ab7aa745be3d5155678598f38)) - arch-fan
- (**camera**) turn it off, and freeze its picture - ([1dbbed5](https://github.com/arch-fan/bloodcam/commit/1dbbed5f42b0ec2cfc01ed286f45a37482b70782)) - arch-fan
- (**desktop**) bring the icon nearer to the drop of blood-lang.org - ([484cefb](https://github.com/arch-fan/bloodcam/commit/484cefb7a7be155fe93e0418f854bc6968036126)) - arch-fan
- (**desktop**) call it Bloodcam where people read it - ([aab1dd3](https://github.com/arch-fan/bloodcam/commit/aab1dd38dfd8d0a8185a3268e04e44822e485c7b)) - arch-fan
- (**fedora**) a package that needs no terminal - ([060ba68](https://github.com/arch-fan/bloodcam/commit/060ba685160495ea41e14e6497640a9320b5711e)) - arch-fan
- (**look**) the bar of a call, with its icons and its panels - ([d63f2d7](https://github.com/arch-fan/bloodcam/commit/d63f2d7be4827acd859b549786c94ad8ba5b6f27)) - arch-fan
- (**look**) turn a ring while something is being done - ([1295409](https://github.com/arch-fan/bloodcam/commit/129540925622fe850d66a1bba2561353da765d85)) - arch-fan
- (**microphone**) take more of the noise out, 30 dB and not 24 - ([c9557f5](https://github.com/arch-fan/bloodcam/commit/c9557f5627a5788c83e7bf302d2cae12bcef5dc1)) - arch-fan
- (**microphone**) turn it off, with silence for the others - ([6cd5d26](https://github.com/arch-fan/bloodcam/commit/6cd5d26a40ef010bbb1776ed8c02dfd2af1c3301)) - arch-fan
- (**models**) download the models that are missing - ([643c212](https://github.com/arch-fan/bloodcam/commit/643c212c954edffc68721aede33b2bdc7146c8de)) - arch-fan
- (**nix**) call the virtual camera Bloodcam - ([eb2a269](https://github.com/arch-fan/bloodcam/commit/eb2a2698e9257444e4302020a5190b013a21f6f4)) - arch-fan
- (**packaging**) add an archive for the systems without a package - ([5615923](https://github.com/arch-fan/bloodcam/commit/5615923ed84360481a99e33c0e3224e27b50e179)) - arch-fan
- (**tray**) draw the icons of the microphone that is off at each size - ([ce63b6d](https://github.com/arch-fan/bloodcam/commit/ce63b6d6ea2935faaf425e99ba371e13b872841c)) - arch-fan
- (**tray**) the camera, the microphone and the freeze in the menu - ([64709f0](https://github.com/arch-fan/bloodcam/commit/64709f0f27280bd9015e110395791c8c71311265)) - arch-fan
- (**window**) the picture with a bar under it, as in a call - ([2efb1ea](https://github.com/arch-fan/bloodcam/commit/2efb1ea6b07158104512e67d79e461c9bf5a8655)) - arch-fan
- (**window**) only open on Wayland, and say so on the desktop - ([54961eb](https://github.com/arch-fan/bloodcam/commit/54961ebcf2c462ede36c7db98e7dd4ab04c820a9)) - arch-fan
- (**window**) start with the session on Fedora, if the user wants - ([96c79f1](https://github.com/arch-fan/bloodcam/commit/96c79f147bc8f53bc67827e317d440397b3df9f0)) - arch-fan
- (**window**) add the virtual camera with a button on Fedora - ([645016b](https://github.com/arch-fan/bloodcam/commit/645016bad47afa833871ae0d26c8961adc5b61df)) - arch-fan
- (**window**) go on without the window until the user quits - ([f13267a](https://github.com/arch-fan/bloodcam/commit/f13267ac7f55412cb62192df1d075297a99b7a80)) - arch-fan
- (**window**) turn a ring while the camera or the microphone starts - ([338aa8f](https://github.com/arch-fan/bloodcam/commit/338aa8fbd9c5c08f5994ae4cc79e60da32454bcf)) - arch-fan
- (**window**) show in grey what does nothing while its card is off - ([87ad46a](https://github.com/arch-fan/bloodcam/commit/87ad46a43dbf2b78a8e2d96465e5b1ec56405238)) - arch-fan
- (**window**) give it the look of blood-lang.org - ([6862c18](https://github.com/arch-fan/bloodcam/commit/6862c18e797071894e3bd87492983fc00f39fad6)) - arch-fan
- (**window**) a smallest size, where everything can still be used - ([e9678c2](https://github.com/arch-fan/bloodcam/commit/e9678c21ff5e51122d5a73796d1c77f56cd2e510)) - arch-fan
- (**window**) buttons to turn both off, and to freeze the picture - ([683fe4b](https://github.com/arch-fan/bloodcam/commit/683fe4ba1aa640df81633d9586a54bfac4463309)) - arch-fan
#### Bug Fixes
- (**bench**) check the noise removal with a voice whose pitch moves - ([0500344](https://github.com/arch-fan/bloodcam/commit/050034454ae6ff19b9d40f0d688d1a86642a5d4d)) - arch-fan
- (**camera**) do not say that the model is missing while the one that has come loads - ([45dbf38](https://github.com/arch-fan/bloodcam/commit/45dbf38625ee06c098fb8929986b83c78c940e5d)) - arch-fan
- (**camera**) use a virtual camera that comes later, once the panel of the camera is opened - ([26ebb5d](https://github.com/arch-fan/bloodcam/commit/26ebb5da48cd2859cd09596ccbd062f457872db3)) - arch-fan
- (**camera**) do not offer the virtual camera that is open as a camera - ([fb02a9a](https://github.com/arch-fan/bloodcam/commit/fb02a9ab90444f8810fba8fe6b8aea32cc4bd765)) - arch-fan
- (**camera**) count the first run of an engine as part of its load - ([8885432](https://github.com/arch-fan/bloodcam/commit/8885432e7469dc1c4f9be3e743a2614dbe9e73cf)) - arch-fan
- (**camera**) say the rate of the virtual camera as Firefox can take it - ([64958e2](https://github.com/arch-fan/bloodcam/commit/64958e2b5977b0340d1ee43e13236c1fed6f03f2)) - arch-fan
- (**camera**) say which camera was unplugged, by its name - ([60e7aa2](https://github.com/arch-fan/bloodcam/commit/60e7aa2242f22f5d51fe8761ca20e980de0e047a)) - arch-fan
- (**camera**) start off after the program was killed with a frozen picture - ([7922282](https://github.com/arch-fan/bloodcam/commit/7922282b82b024d9c1c7de0ce84073b1b513f79b)) - arch-fan
- (**camera**) show a camera that is in use, also if it was so before the start - ([84fd458](https://github.com/arch-fan/bloodcam/commit/84fd458167e69d5d113bbe44c434640238b551e7)) - arch-fan
- (**camera**) go on with the dark picture while the camera fails - ([b304ad6](https://github.com/arch-fan/bloodcam/commit/b304ad6319fba5e50420cd51a28f742989e7dba1)) - arch-fan
- (**camera**) do not give a picture that is newer than the click - ([895ca58](https://github.com/arch-fan/bloodcam/commit/895ca5883975e18d5d8140a17fcfd1ce79613c50)) - arch-fan
- (**camera**) turn it off at once, also while an engine loads - ([eeba2ba](https://github.com/arch-fan/bloodcam/commit/eeba2ba156635a195583e848f7a90a19334d194c)) - arch-fan
- (**camera**) keep in the list a camera that lets no more programs in - ([8bb378f](https://github.com/arch-fan/bloodcam/commit/8bb378fa4539888a08ab3bfba7616730371b5adc)) - arch-fan
- (**dbus**) wait until the desktop has taken a notification - ([dc3ab45](https://github.com/arch-fan/bloodcam/commit/dc3ab4581df29d201783045487dd68f4df713c8d)) - arch-fan
- (**fedora**) see when a desktop has turned off the start with the session - ([5f2d2c3](https://github.com/arch-fan/bloodcam/commit/5f2d2c3d65b35c4f936a3415fe0d16057785883a)) - arch-fan
- (**fedora**) leave the other keys that wait to be accepted as they are - ([d184a83](https://github.com/arch-fan/bloodcam/commit/d184a8336bfce59c83ded5b0aa60753e6babef3a)) - arch-fan
- (**fedora**) wait until the user can open the virtual camera before saying that it is ready - ([3117f51](https://github.com/arch-fan/bloodcam/commit/3117f51812dea91f452d1c72ea2f0f54dd54347e)) - arch-fan
- (**look**) keep the colour of the question that removes a picture - ([1e02d26](https://github.com/arch-fan/bloodcam/commit/1e02d26becd247f98f917cfa14a70d38e84fdc5a)) - arch-fan
- (**microphone**) go on with the filter that works when the one that was chosen is missing - ([c5a3a73](https://github.com/arch-fan/bloodcam/commit/c5a3a73528606fe7d744a30d698f15282ff3fd2c)) - arch-fan
- (**microphone**) give silence from the start while it is off - ([0ebc516](https://github.com/arch-fan/bloodcam/commit/0ebc516610f34f5d0e2267e74ceb1e0a22f894e7)) - arch-fan
- (**models**) do not load the engine of the camera again when a model for the noise comes - ([4fa7635](https://github.com/arch-fan/bloodcam/commit/4fa7635f586dc5c26c0a696fc92304e714a0b5cf)) - arch-fan
- (**settings**) start off when what was chosen cannot be read - ([421f8cd](https://github.com/arch-fan/bloodcam/commit/421f8cd11858d6f0fa416d4276f83a85d1bd8465)) - arch-fan
- (**window**) say why a password or a download was not accepted - ([4c6d878](https://github.com/arch-fan/bloodcam/commit/4c6d87836a761822a753243781144e7c02ce56c8)) - arch-fan
- (**window**) do not wait for ever for a desktop that does not answer a notification - ([53e7db7](https://github.com/arch-fan/bloodcam/commit/53e7db7edbfe9604ecbe6b04f49accf3259807f7)) - arch-fan
- (**window**) say how adding the virtual camera went also with the camera off - ([5372311](https://github.com/arch-fan/bloodcam/commit/5372311b18ad7df4b41d160ac463f8da0b30343d)) - arch-fan
- (**window**) say what does not work in words for anybody - ([fd7a665](https://github.com/arch-fan/bloodcam/commit/fd7a665b1ff11423f93c2dabbc695366d37773c5)) - arch-fan
- (**window**) do not end when the name of a camera starts with a letter as É - ([11cb5cb](https://github.com/arch-fan/bloodcam/commit/11cb5cbf096f7ebbfb257a835e2ffbfd3e0cd1ef)) - arch-fan
- (**window**) say what does not work before what is off - ([80f849d](https://github.com/arch-fan/bloodcam/commit/80f849da741e0af4bfeb87b1aa202ffbbb0ac5f6)) - arch-fan
- (**window**) do not undo what the tray changes in the same moment - ([78db20f](https://github.com/arch-fan/bloodcam/commit/78db20fa21bb7e8a0379266723b21bed9343d463)) - arch-fan
- (**window**) let everything fit in the smallest size with the bar at the top - ([1a1bee2](https://github.com/arch-fan/bloodcam/commit/1a1bee28768085910f716fd2c261fa7aa3ccf7cc)) - arch-fan
- (**window**) draw it again when it opens, so that it is never black - ([d011496](https://github.com/arch-fan/bloodcam/commit/d011496b61c7ab74a7fdb6bad1dfb2367056d7bf)) - arch-fan
#### Performance Improvements
- (**microphone**) count with 8 bits in Best where the processor can - ([b483891](https://github.com/arch-fan/bloodcam/commit/b4838915a534ed812e55070e95dea1f4cf674e74)) - arch-fan
- (**window**) let the camera rest while nobody sees the window - ([3d8f520](https://github.com/arch-fan/bloodcam/commit/3d8f520338284c42f55b12693144955dc2379d40)) - arch-fan
#### Documentation
- write the README again, with pictures and one command to install - ([a8dc060](https://github.com/arch-fan/bloodcam/commit/a8dc060cc6ecf2437c2881274c1cd1c02254733b)) - arch-fan
- take the program from stable in a flake - ([c5042d2](https://github.com/arch-fan/bloodcam/commit/c5042d22bf96f9bc7a553ae8bce10f2c7cbc8c7b)) - arch-fan
- the new window in the README and in the settings - ([ddd2560](https://github.com/arch-fan/bloodcam/commit/ddd256053ab14c6f03bd774cf113407fc9f66479)) - arch-fan
- the trays of KDE and GNOME have been tried - ([bb11c2b](https://github.com/arch-fan/bloodcam/commit/bb11c2befc60dd6d12577967a328a8bbb43790d2)) - arch-fan
- how to have it on Fedora, and where its files are - ([d5227bb](https://github.com/arch-fan/bloodcam/commit/d5227bba017b8a5e1182201c3827d392bec9dd7b)) - arch-fan
- how to quit, and when the camera starts off - ([d584570](https://github.com/arch-fan/bloodcam/commit/d584570b13e7a2e8bb056cbf860a3a9240e6e878)) - arch-fan
- say what off, frozen and at rest are - ([9627a17](https://github.com/arch-fan/bloodcam/commit/9627a178078fe0fa6317732a614445060fca00f2)) - arch-fan

- - -

## [v0.1.1](https://github.com/arch-fan/bloodcam/compare/5466c206932f8498b853ce9fda46a5b7647d5d93..v0.1.1) - 2026-12-29
#### Bug Fixes
- let the bench take the engines that are chosen by themselves - ([19b9bbd](https://github.com/arch-fan/bloodcam/commit/19b9bbdc534186c31a038725d5a930c92e9f074a)) - arch-fan
#### Performance Improvements
- (**microphone**) add with VPDPWSSD where the processor has it - ([c8c1ab1](https://github.com/arch-fan/bloodcam/commit/c8c1ab18c01bc1b9ef8a172f3c933ee638bafaf5)) - arch-fan
- (**microphone**) take four vectors at a time through the sigmoids of a GRU - ([4c7cca5](https://github.com/arch-fan/bloodcam/commit/4c7cca5edb6e26b343cf6cd1d6316ca2bbfdf182)) - arch-fan
- (**microphone**) convolve a few rows at a time - ([c1e9516](https://github.com/arch-fan/bloodcam/commit/c1e9516357e9eb13dad62e4f74bd62119262f7a5)) - arch-fan
- (**microphone**) copy what the GRU along the bins give as whole rows - ([5466c20](https://github.com/arch-fan/bloodcam/commit/5466c206932f8498b853ce9fda46a5b7647d5d93)) - arch-fan
#### Documentation
- give the new times of the noise removal - ([b64e891](https://github.com/arch-fan/bloodcam/commit/b64e891d06b681819ce3281fffc1dc11cde1d082)) - arch-fan
- say why the NPU and the sound are in C - ([e9a2c37](https://github.com/arch-fan/bloodcam/commit/e9a2c379fb6d1fc68574bc87114fe7dfa2bb4e53)) - arch-fan

- - -

## [v0.1.0](https://github.com/arch-fan/bloodcam/compare/b319bc58af264b24df1916d37b3dcaf87587663b..v0.1.0) - 2026-12-29
#### Features
- (**camera**) read the webcam, and give other programs a virtual one - ([0f4a69c](https://github.com/arch-fan/bloodcam/commit/0f4a69cfd0817828add845328eb4cc92a08f2b90)) - arch-fan
- (**camera**) take the background out of the picture - ([26e02d7](https://github.com/arch-fan/bloodcam/commit/26e02d711e58abd935f6b229aabaae4dc41d93ce)) - arch-fan
- (**camera**) share the work with the NPU of an Intel processor - ([36d8a21](https://github.com/arch-fan/bloodcam/commit/36d8a21556f0a4ba073252b6e52d6057c83386a8)) - arch-fan
- (**camera**) run on the GPU, through Vulkan - ([57798df](https://github.com/arch-fan/bloodcam/commit/57798df0b4df6650d786682089eac664fb68f47b)) - arch-fan
- (**desktop**) give the program an icon - ([dd6aeee](https://github.com/arch-fan/bloodcam/commit/dd6aeee04a77ca883fc8095ea3a58579e3b5d2c9)) - arch-fan
- (**desktop**) stay in the system tray, with a menu - ([48235ed](https://github.com/arch-fan/bloodcam/commit/48235ed0a43497105a654c523ec504204c7404cd)) - arch-fan
- (**desktop**) choose pictures with the file chooser of the desktop - ([78b23b1](https://github.com/arch-fan/bloodcam/commit/78b23b1c4e2d3e6c96b216aa3de8591f238af234)) - arch-fan
- (**desktop**) run once in each session - ([662ee51](https://github.com/arch-fan/bloodcam/commit/662ee5168ad6423bce304fe254c22d3ece3e9697)) - arch-fan
- (**microphone**) take the noise out of the voice, in three levels - ([3bb1b22](https://github.com/arch-fan/bloodcam/commit/3bb1b22acfadb026f8ae0f35e5c2211205b0002e)) - arch-fan
- (**microphone**) give other programs a virtual microphone - ([600534a](https://github.com/arch-fan/bloodcam/commit/600534ab05a69e504c61b5b0cdda9dd3f155345e)) - arch-fan
- (**nix**) set it up from NixOS and Home Manager - ([4562e66](https://github.com/arch-fan/bloodcam/commit/4562e66c4011478087c56ca698ab656780c5762c)) - arch-fan
- (**nix**) install it with Nix, with its models and its entry in the menu - ([fc94d69](https://github.com/arch-fan/bloodcam/commit/fc94d69543bfee869dabb3d72abc8f795bf1597f)) - arch-fan
- blur or change your background, and clean your voice, from one window - ([61f53dd](https://github.com/arch-fan/bloodcam/commit/61f53dd4f1eb87f00b1cef0ac94284655fa6a553)) - arch-fan
- read the models as their authors publish them - ([9a37f62](https://github.com/arch-fan/bloodcam/commit/9a37f6251f226248591347916384d385ca59afc6)) - arch-fan
#### Documentation
- say how to install it, use it and change it - ([f8f6660](https://github.com/arch-fan/bloodcam/commit/f8f6660c2942f75d2b2b545a97aa6b104528d2d4)) - arch-fan

- - -

Changelog generated by [cocogitto](https://github.com/cocogitto/cocogitto).