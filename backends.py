"""Player ABIs. Adapters choose one; never inspect a device model here."""
from core import BUTTONS, KEYS


def desktop(spec, movie, player, folder, work, p, env):
    saves = folder / 'saves'
    if any(v!='off' for v in p['turbo'].values()): raise ValueError('Turbo unavailable on desktop backend')
    cmd = [str(player), '--storage','disk','--save-directory',str(saves),'--config',str(folder / 'config'),
           '--cache-directory',str(folder / 'cache'),'--tcp-connections','deny','--open-url-mode','deny']
    if spec.get('renderer'): cmd.extend(['--graphics',spec['renderer']])
    for b, k in p['bindings'].items(): cmd.extend(['-B', b+'='+k])
    cmd.append(str(movie))
    return cmd


def classic(spec, movie, player, folder, work, p, env):
    multi = movie.parent != spec['library']; saves = folder / 'saves'
    import platform
    if platform.machine() != spec['arch']: raise ValueError('Not the selected CPU architecture')
    data = work / 'ruffle_data'; data.mkdir()
    if multi:
        for item in movie.parent.iterdir():
            if item==movie or item.name.startswith('.'): continue
            if item.name.lower() in ('movie.swf','storage','config.ron'): raise ValueError('Reserved asset name: '+item.name)
            # Don't import symlinked trees from another game/library.
            if item.is_symlink() or (item.is_dir() and any(p.is_symlink() for p in item.rglob('*'))):
                raise ValueError('Symlinks not supported in bundles')
            (data / item.name).symlink_to(item)
    (data/'movie.swf').symlink_to(movie); (data/'storage').symlink_to(saves, target_is_directory=True)
    mappings = ','.join('"%s":%d' % (b.replace('d-pad','dpad'),KEYS[k]) for b,k in p['bindings'].items())
    (data/'config.ron').write_text('Config(gamepad_config:{'+mappings+'},swf_url:None,swf_name:Some("movie.swf"))')
    env.update(SDL_VIDEODRIVER=spec['renderer'], SDL_AUDIODRIVER=spec['audio'])
    if any(v!='off' for v in p['turbo'].values()):
        shim = spec['base'] / 'native' / 'turbo.so'
        if not shim.is_file(): raise ValueError('This build does not include turbo')
        # LD_PRELOAD tokenizes paths on whitespace. Private short path, session lifetime.
        link = work/'turbo.so'; link.symlink_to(shim)
        if any(c.isspace() or c==':' for c in str(link)): raise ValueError('Temporary path incompatible with turbo')
        env['LD_PRELOAD']=str(link) + ((':'+env['LD_PRELOAD']) if env.get('LD_PRELOAD') else '')
        env['JJF_TURBO']=''.join({'off':'-','hold':'h','toggle':'t'}[p['turbo'][b]] for b in BUTTONS[:3])
    return [str(player)]


BACKENDS = {'desktop': desktop, 'classic': classic}
