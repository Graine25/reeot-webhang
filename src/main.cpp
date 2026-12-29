// Makes reeot_webhang.pkz from the code of the mod and assets/

#include <cstdio>

#include "Resource/RZAnimScene.h"
#include "mod_chunks.h"

int main(int argc, char** argv) try {
  const std::string code = argv[1];
  const std::string assets = argv[2];

  std::vector<RZAnimEdit> poses;
  for (const char* name :
       {"WebHang_In", "WebHang_Loop", "WebHang_Out", "WebHang_Shot_2099", "WebHang_Shot_Amazing"}) {
    const RZAnimScene scene = RZAnimScene::Load(assets + "/" + name + ".glb");
    for (const std::string& warning : scene.warnings) {
      std::printf("%s: %s\n", name, warning.c_str());
    }
    poses.push_back(scene.clip);
  }

  PKPackage pak = PKPackage();
  pak.insert(ModChunks::Root());
  pak.last().insert(ModChunks::File("reeot_webhang.wasm", code));
  pak.last().insert(ModChunks::File("animations/webhang.pkz", RZAnimEdit::BuildPackage(poses, 1)));
  ModChunks::Link(pak);
  pak.WriteToFile(argv[3], true);
  return 0;
} catch (const std::exception& error) {
  std::puts(error.what());
  return 1;
}
