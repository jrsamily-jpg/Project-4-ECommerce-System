// Each tab has its own store. Reloading replays only that tab's saved actions.
const campusPagesRequest = (() => {
  const storageKey = location.pathname.replace(/index\.html$/, '') + 'campus-events-v1';
  let engine, events;
  function query(operation, value) {
    return JSON.parse(engine.ccall('campus_query', 'string', ['string','string'], [operation,value]));
  }
  function restore() {
    const seed = JSON.parse(engine.ccall('campus_init', 'string', [], []));
    if (seed.error) throw Error(seed.error);
    for (const event of events) {
      const reply = query('command', event.command);
      if (reply.error !== event.reply.error) throw Error('Saved demo actions could not be restored.');
    }
  }
  const ready = createCampus().then(module => {
    engine = module;
    events = JSON.parse(sessionStorage.getItem(storageKey) || '[]');
    restore();
  });
  function reply(data) {
    return new Response(JSON.stringify(data.error ? {message:data.error} : data), {status:data.error ? 400 : 200});
  }
  return async (path, options = {}) => {
    await ready;
    const url = new URL(path, location.origin);
    if (url.pathname === '/api/state') return reply(query('state', url.searchParams.get('sort')));
    if (url.pathname === '/api/related') return reply(query('related', url.searchParams.get('id')));
    if (url.pathname !== '/api/actions' || options.method !== 'POST') throw Error('Unknown dashboard request.');
    const command = options.body;
    const id = options.headers['X-Request-ID'];
    const previous = events.find(event => event.id === id);
    if (previous) return reply(previous.command === command ? previous.reply : {error:'Request ID already used'});
    const data = query('command', command);
    // Rejecting an unavailable item during fulfillment consumes the queue head.
    if (!data.error || (command === 'process' && ['unknown product','insufficient stock'].includes(data.error))) {
      const next = [...events, {id,command,reply:data}];
      try { sessionStorage.setItem(storageKey, JSON.stringify(next)); }
      catch (error) { restore(); throw error; }
      events = next;
    }
    return reply(data);
  };
})();
